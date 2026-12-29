#include "RunningServer.h"
#include "TestClient.h"
#include "tests/MessageText.h"
#include "tests/Printing.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <chrono>
#include <string>
#include <thread>
#include <tuple>

using namespace quiz::protocol;
using namespace std::chrono_literals;
using CloseCode = TestClient::CloseCode;
using Catch::Matchers::ContainsSubstring;

namespace
{
	namespace asio = boost::asio;

	// Two new players can still play, so the server has survived.
	void ExpectStillWorks(const RunningServer& server)
	{
		TestClient ana(server.Port(), "Ana");
		TestClient bogdan(server.Port(), "Bogdan");
		CHECK(ana.Receive() == ServerMessage{GameStarted{.opponents = {"Bogdan"}, .question = kQuestion.text, .options = kQuestion.options}});
	}

	// Sends bytes without speaking WebSocket, and returns all that comes back
	// until the server closes the connection.
	[[nodiscard]] std::string SendRaw(const RunningServer& server, const std::string& bytes)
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
		INFO("the server kept the connection open");
		CHECK(closed);
		return response;
	}

	[[nodiscard]] quiz::GameServer::Settings WithShortTimeouts()
	{
		return {.loginTimeout = 200ms, .keepAlive = 100ms, .timeouts = {.handshake = 200ms, .idle = 400ms}};
	}
}

TEST_CASE("The server rejects garbage", "[connection]")
{
	RunningServer server;
	for (const std::string& text : {std::string("garbage"), std::string(), std::string("{}"), MessageText(Answer::kType, {{keys::kOption, "4"}})})
	{
		CAPTURE(text);
		TestClient client(server.Port());
		client.SendText(text);
		CHECK(client.Receive() == ServerMessage{Error{ErrorCode::InvalidMessage}});
		CHECK(client.WaitForClose() == CloseCode::policy_error);
	}
	ExpectStillWorks(server);
}

TEST_CASE("The server rejects binary messages", "[connection]")
{
	RunningServer server;
	TestClient client(server.Port());
	client.SendBinary(Serialize(ClientMessage{Login{"Ana"}}));
	CHECK(client.Receive() == ServerMessage{Error{ErrorCode::InvalidMessage}});
	CHECK(client.WaitForClose() == CloseCode::policy_error);
}

TEST_CASE("The server rejects oversized messages", "[connection]")
{
	RunningServer server;
	TestClient client(server.Port());
	client.SendText(std::string(kMaxClientMessageBytes + 1, ' '));
	CHECK(client.WaitForClose() == CloseCode::too_big);
	ExpectStillWorks(server);
}

TEST_CASE("The server rejects clients of another version", "[connection]")
{
	RunningServer server;
	TestClient client(server.Port());
	client.SendText(MessageText(Login::kType, {{keys::kVersion, std::to_string(kVersion + 1)}, {keys::kName, Quoted("Ana")}}));
	CHECK(client.Receive() == ServerMessage{Error{ErrorCode::UnsupportedVersion}});
	CHECK(client.WaitForClose() == CloseCode::policy_error);
}

TEST_CASE("A bad name can be corrected", "[connection]")
{
	RunningServer server;
	TestClient client(server.Port());
	client.Send(Login{""});
	CHECK(client.Receive() == ServerMessage{Error{ErrorCode::BadName}});
	client.Send(Login{"Ana"});
	CHECK(client.Receive() == ServerMessage{LoggedIn{}});
}

TEST_CASE("The server rejects messages in the wrong order", "[connection]")
{
	RunningServer server;
	TestClient client(server.Port());
	client.Send(Answer{1});
	CHECK(client.Receive() == ServerMessage{Error{ErrorCode::NotInGame}});
	client.Send(Login{"Ana"});
	CHECK(client.Receive() == ServerMessage{LoggedIn{}});
	client.Send(Answer{1});
	CHECK(client.Receive() == ServerMessage{Error{ErrorCode::NotInGame}});
	client.Send(Login{"Ana"});
	CHECK(client.Receive() == ServerMessage{Error{ErrorCode::InvalidMessage}});
	CHECK(client.WaitForClose() == CloseCode::policy_error);
	ExpectStillWorks(server);
}

TEST_CASE("The server turns other programs away", "[connection]")
{
	RunningServer server(WithShortTimeouts());
	CHECK_THAT(SendRaw(server, "GET / HTTP/1.1\r\nHost: localhost\r\n\r\n"), !ContainsSubstring("101 Switching Protocols"));
	CHECK(SendRaw(server, std::string(100'000, 'x')) == "");
	ExpectStillWorks(server);
}

TEST_CASE("A connection is closed if nothing is ever sent", "[connection]")
{
	RunningServer server(WithShortTimeouts());
	CHECK(SendRaw(server, "") == "");
}

TEST_CASE("A connection is closed without a login", "[connection]")
{
	RunningServer server(WithShortTimeouts());
	TestClient client(server.Port());
	CHECK(client.WaitForClose() == CloseCode::policy_error);
}

TEST_CASE("A connection stays open while a player waits", "[connection]")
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
	CHECK(ana.Receive() == ServerMessage{GameStarted{.opponents = {"Bogdan"}, .question = kQuestion.text, .options = kQuestion.options}});
}

// Like a laptop that went to sleep: connected, but it answers nothing.
TEST_CASE("A connection is closed when a player stops responding", "[connection]")
{
	RunningServer server(WithShortTimeouts());
	TestClient silent(server.Port(), "Silent");
	TestClient ana(server.Port(), "Ana");
	CHECK(ana.Receive() == ServerMessage{GameStarted{.opponents = {"Silent"}, .question = kQuestion.text, .options = kQuestion.options}});
	CHECK(ana.Receive() == ServerMessage{OpponentForfeit{"Silent"}});
}

TEST_CASE("Players are told regularly that the server is still there", "[connection]")
{
	RunningServer server({.keepAlive = 100ms});
	TestClient ana(server.Port());
	ana.Send(Login{"Ana"});
	CHECK(ana.ReceiveKeepAlive() == KeepAlive{100ms}); // before anything else
	CHECK(ana.Receive() == ServerMessage{LoggedIn{}});
	const auto start = std::chrono::steady_clock::now();
	for (int i = 0; i < 5; ++i)
	{
		CHECK(ana.ReceiveKeepAlive() == KeepAlive{100ms});
	}
	CHECK(std::chrono::steady_clock::now() - start > 200ms);
}

TEST_CASE("A connection is cut when a client never reads", "[connection]")
{
	RunningServer server;
	TestClient flooder(server.Port(), 4096);
	flooder.Send(Login{"Flooder"});
	const std::string answer = Serialize(ClientMessage{Answer{1}});
	const auto flood = [&]
	{
		for (int i = 0; i < 200'000; ++i)
		{
			flooder.SendText(answer);
		}
	};
	CHECK_THROWS_AS(flood(), std::exception);
	ExpectStillWorks(server);
}

TEST_CASE("Players are told when the server stops", "[connection]")
{
	RunningServer server;
	TestClient notLoggedIn(server.Port());
	// Logging in second shows that the server has finished accepting both.
	TestClient waiting(server.Port(), "Ana");
	server.BeginStop();
	CHECK(waiting.WaitForClose() == CloseCode::going_away);
	CHECK(notLoggedIn.WaitForClose() == CloseCode::going_away);
	server.Stop();
	CHECK_THROWS(TestClient(server.Port()));
}

TEST_CASE("A client that doesn't respond can't keep the server running", "[connection]")
{
	RunningServer server(WithShortTimeouts());
	const TestClient silent(server.Port(), "Silent");
	const auto start = std::chrono::steady_clock::now();
	server.Stop();
	CHECK(std::chrono::steady_clock::now() - start < 3s);
}
