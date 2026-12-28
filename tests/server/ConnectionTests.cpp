#include "RunningServer.h"
#include "TestClient.h"

#include <gmock/gmock.h>

#include <chrono>
#include <string>
#include <thread>
#include <tuple>

using namespace quiz::protocol;
using namespace std::chrono_literals;
using CloseCode = TestClient::CloseCode;
using testing::HasSubstr;
using testing::Not;

namespace
{
	namespace asio = boost::asio;

	// Two new players can still play, so the server has survived.
	void ExpectStillWorks(const RunningServer& server)
	{
		TestClient ana(server.Port(), "Ana");
		TestClient bogdan(server.Port(), "Bogdan");
		EXPECT_EQ(ana.Receive(), (ServerMessage{GameStarted{{"Bogdan"}, kQuestion.text, kQuestion.options}}));
	}

	// Sends bytes without speaking WebSocket, and returns all that comes back
	// until the server closes the connection.
	std::string SendRaw(const RunningServer& server, const std::string& bytes)
	{
		asio::io_context context;
		asio::ip::tcp::socket socket(context);
		socket.connect({asio::ip::address_v4::loopback(), server.Port()});
		// Fails if the server closes the connection before it has read all.
		boost::system::error_code ignored;
		asio::write(socket, asio::buffer(bytes), ignored);

		std::string response;
		bool closed = false;
		asio::async_read(socket, asio::dynamic_buffer(response), [&](boost::system::error_code, std::size_t) { closed = true; });
		context.run_for(5s);
		EXPECT_TRUE(closed) << "the server kept the connection open";
		return response;
	}

	quiz::GameServer::Settings WithShortTimeouts()
	{
		return {.loginTimeout = 200ms, .timeouts = {.handshake = 200ms, .idle = 400ms}};
	}
}

TEST(Connection, GarbageIsRejected)
{
	RunningServer server;
	for (const std::string text : {"garbage", "", "{}", R"({"type":"answer","option":4})"})
	{
		TestClient client(server.Port());
		client.SendText(text);
		EXPECT_EQ(client.Receive(), ServerMessage{Error{ErrorCode::BadMessage}}) << text;
		EXPECT_EQ(client.WaitForClose(), CloseCode::policy_error) << text;
	}
	ExpectStillWorks(server);
}

TEST(Connection, BinaryMessagesAreRejected)
{
	RunningServer server;
	TestClient client(server.Port());
	client.SendBinary(Serialize(ClientMessage{Login{"Ana"}}));
	EXPECT_EQ(client.Receive(), ServerMessage{Error{ErrorCode::BadMessage}});
	EXPECT_EQ(client.WaitForClose(), CloseCode::policy_error);
}

TEST(Connection, OversizedMessagesAreRejected)
{
	RunningServer server;
	TestClient client(server.Port());
	client.SendText(std::string(kMaxClientMessageBytes + 1, ' '));
	EXPECT_EQ(client.WaitForClose(), CloseCode::too_big);
	ExpectStillWorks(server);
}

TEST(Connection, OtherVersionsAreRejected)
{
	RunningServer server;
	TestClient client(server.Port());
	client.SendText(R"({"type":"login","version":2,"name":"Ana"})");
	EXPECT_EQ(client.Receive(), ServerMessage{Error{ErrorCode::UnsupportedVersion}});
	EXPECT_EQ(client.WaitForClose(), CloseCode::policy_error);
}

TEST(Connection, ABadNameCanBeCorrected)
{
	RunningServer server;
	TestClient client(server.Port());
	client.Send(Login{""});
	EXPECT_EQ(client.Receive(), ServerMessage{Error{ErrorCode::BadName}});
	client.Send(Login{"Ana"});
	EXPECT_EQ(client.Receive(), ServerMessage{LoggedIn{}});
}

TEST(Connection, MessagesInTheWrongOrderAreRejected)
{
	RunningServer server;
	TestClient client(server.Port());
	client.Send(Answer{1});
	EXPECT_EQ(client.Receive(), ServerMessage{Error{ErrorCode::NotInGame}});
	client.Send(Login{"Ana"});
	EXPECT_EQ(client.Receive(), ServerMessage{LoggedIn{}});
	client.Send(Answer{1});
	EXPECT_EQ(client.Receive(), ServerMessage{Error{ErrorCode::NotInGame}});
	client.Send(Login{"Ana"});
	EXPECT_EQ(client.Receive(), ServerMessage{Error{ErrorCode::BadMessage}});
	EXPECT_EQ(client.WaitForClose(), CloseCode::policy_error);
	ExpectStillWorks(server);
}

TEST(Connection, OtherProgramsAreTurnedAway)
{
	RunningServer server(WithShortTimeouts());
	EXPECT_THAT(SendRaw(server, "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n"), Not(HasSubstr("101 Switching Protocols")));
	EXPECT_EQ(SendRaw(server, std::string(100'000, 'x')), "");
	ExpectStillWorks(server);
}

TEST(Connection, IsClosedIfNothingIsEverSent)
{
	RunningServer server(WithShortTimeouts());
	EXPECT_EQ(SendRaw(server, ""), "");
}

TEST(Connection, IsClosedWithoutALogin)
{
	RunningServer server(WithShortTimeouts());
	TestClient client(server.Port());
	EXPECT_EQ(client.WaitForClose(), CloseCode::policy_error);
}

TEST(Connection, StaysOpenWhileAPlayerWaits)
{
	RunningServer server(WithShortTimeouts());
	TestClient ana(server.Port(), "Ana");
	std::jthread later([&server]
	{
		// Longer than every timeout. Ana answers the pings meanwhile.
		std::this_thread::sleep_for(1s);
		TestClient bogdan(server.Port(), "Bogdan");
		std::ignore = bogdan.Receive();
	});
	EXPECT_EQ(ana.Receive(), (ServerMessage{GameStarted{{"Bogdan"}, kQuestion.text, kQuestion.options}}));
}

// Like a laptop that went to sleep: connected, but it answers nothing.
TEST(Connection, IsClosedWhenAPlayerStopsResponding)
{
	RunningServer server(WithShortTimeouts());
	TestClient silent(server.Port(), "Silent");
	TestClient ana(server.Port(), "Ana");
	EXPECT_EQ(ana.Receive(), (ServerMessage{GameStarted{{"Silent"}, kQuestion.text, kQuestion.options}}));
	EXPECT_EQ(ana.Receive(), ServerMessage{OpponentLeft{"Silent"}});
}

TEST(Connection, IsCutWhenAClientNeverReads)
{
	RunningServer server;
	TestClient flooder(server.Port(), 4096);
	flooder.Send(Login{"Flooder"});
	const std::string answer = Serialize(ClientMessage{Answer{1}});
	EXPECT_THROW(
		for (int i = 0; i < 200'000; ++i)
		{
			flooder.SendText(answer);
		},
		std::exception);
	ExpectStillWorks(server);
}

TEST(Connection, PlayersAreToldWhenTheServerStops)
{
	RunningServer server;
	TestClient notLoggedIn(server.Port());
	// Logging in second shows that the server has finished accepting both.
	TestClient waiting(server.Port(), "Ana");
	server.BeginStop();
	EXPECT_EQ(waiting.WaitForClose(), CloseCode::going_away);
	EXPECT_EQ(notLoggedIn.WaitForClose(), CloseCode::going_away);
	server.Stop();
	EXPECT_ANY_THROW(TestClient(server.Port()));
}

TEST(Connection, AClientThatDoesNotRespondCannotKeepTheServerRunning)
{
	RunningServer server(WithShortTimeouts());
	const TestClient silent(server.Port(), "Silent");
	const auto start = std::chrono::steady_clock::now();
	server.Stop();
	EXPECT_LT(std::chrono::steady_clock::now() - start, 3s);
}
