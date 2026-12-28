#include "Player.h"

#include "tests/client/FakeServer.h"

#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>

#include <gtest/gtest.h>

#include <chrono>
#include <memory>
#include <string>

using namespace quiz::protocol;
using namespace std::chrono_literals;

// What players see when a server does unusual things. The same is tested more
// closely in tests/client, but that can't run in a browser, whose WebSockets
// work differently.
namespace
{
	const GameStarted kGame{{"Bogdan", "Corina"}, "What is 2 + 2?", {"three", "four", "five", "six"}};

	class Client : public testing::TestWithParam<ClientKind>
	{
	protected:
		QWebSocket& LogIn()
		{
			ana->ConnectTo(server.Address(), "Ana");
			QWebSocket& socket = server.Accept();
			EXPECT_EQ(server.Receive(), ClientMessage{Login{"Ana"}});
			FakeServer::Send(socket, LoggedIn{});
			EXPECT_TRUE(ana->Shows("Waiting for another player"));
			return socket;
		}

		QWebSocket& StartGame()
		{
			QWebSocket& socket = LogIn();
			FakeServer::Send(socket, kGame);
			EXPECT_TRUE(ana->Shows("What is 2 + 2?"));
			return socket;
		}

		FakeServer server;
		std::unique_ptr<Player> ana = OpenClient(GetParam());
	};

	bool Closes(const QWebSocket& socket)
	{
		return QTest::qWaitFor([&] { return socket.state() == QAbstractSocket::UnconnectedState; });
	}

	QString AddressOf(const QTcpServer& server)
	{
		return QString("127.0.0.1:%1").arg(server.serverPort());
	}
}

INSTANTIATE_TEST_SUITE_P(EndToEnd, Client, testing::ValuesIn(ClientKinds()), [](const auto& test) { return NameOf(test.param); });

TEST_P(Client, SendsOneAnswerAtATime)
{
	QWebSocket& socket = StartGame();
	EXPECT_TRUE(ana->Shows("Playing against Bogdan, Corina"));
	ana->Click("five");
	EXPECT_EQ(server.Receive(), ClientMessage{Answer{2}});
	EXPECT_FALSE(ana->CanClick("four")) << "the server hasn't checked the first answer yet";
	FakeServer::Send(socket, AnswerChecked{false});
	EXPECT_TRUE(ana->Shows("That's wrong."));

	ana->Click("four");
	EXPECT_EQ(server.Receive(), ClientMessage{Answer{1}});
	FakeServer::Send(socket, AnswerChecked{true});
	EXPECT_TRUE(ana->Shows("That's right!"));
	EXPECT_FALSE(ana->CanClick("six"));
	EXPECT_TRUE(server.HasReceivedNothingMore());
}

TEST_P(Client, ShowsWhoLeftAndWhoIsStillThere)
{
	QWebSocket& socket = StartGame();
	FakeServer::Send(socket, OpponentLeft{"Bogdan"});
	EXPECT_TRUE(ana->Shows("Bogdan left the game"));
	EXPECT_TRUE(ana->Shows("Playing against Corina"));
	EXPECT_TRUE(ana->CanClick("four"));
}

TEST_P(Client, LeavingClosesTheConnection)
{
	const QWebSocket& socket = StartGame();
	ana->Click("Leave game");
	EXPECT_TRUE(ana->Shows("Your name"));
	EXPECT_TRUE(Closes(socket));
}

TEST_P(Client, IgnoresMessagesAtTheWrongTime)
{
	QWebSocket& socket = LogIn();
	FakeServer::Send(socket, AnswerChecked{true});
	FakeServer::Send(socket, OpponentLeft{"Nobody"});
	FakeServer::Send(socket, LoggedIn{});
	FakeServer::Send(socket, kGame);
	EXPECT_TRUE(ana->Shows("What is 2 + 2?"));
	EXPECT_FALSE(ana->Shows("That's right!", 0ms));
	EXPECT_FALSE(ana->Shows("left the game", 0ms));
}

TEST_P(Client, ChecksTheNameBeforeConnecting)
{
	ana->ConnectTo(server.Address(), "  ");
	EXPECT_TRUE(ana->Shows("Please enter your name."));
	ana->ConnectTo(server.Address(), "  Ana  ");
	server.Accept();
	EXPECT_EQ(server.Receive(), ClientMessage{Login{"Ana"}});
}

TEST_P(Client, ChecksTheAddressBeforeConnecting)
{
	for (const char* address : {"local host", "localhost:99999", "http://localhost", "me@localhost"})
	{
		ana->ConnectTo(address, "Ana");
		EXPECT_TRUE(ana->Shows("The server address doesn't look right.")) << address;
		ana->ConnectTo(address, " "); // replaces the message
		EXPECT_TRUE(ana->Shows("Please enter your name."));
	}
}

TEST_P(Client, ReportsServersItCannotUse)
{
	QTcpServer other;
	ASSERT_TRUE(other.listen(QHostAddress::LocalHost));
	const QString address = AddressOf(other);
	// Such as a web server.
	QObject::connect(&other, &QTcpServer::newConnection, &other, [&other]
	{
		other.nextPendingConnection()->write("HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nhi");
	});
	ana->ConnectTo(address, "Ana");
	EXPECT_TRUE(ana->Shows("Can't connect to a quiz server at " + address));

	ana->ConnectTo("no-such-host.invalid", "Ana");
	EXPECT_TRUE(ana->Shows("Can't connect to a quiz server at no-such-host.invalid", 20s));

	other.close(); // so nobody listens
	ana->ConnectTo(address, "Ana");
	EXPECT_TRUE(ana->Shows("Can't connect to a quiz server at " + address));
}

TEST_P(Client, GivesUpOnAServerThatNeverResponds)
{
	QTcpServer silent;
	ASSERT_TRUE(silent.listen(QHostAddress::LocalHost));
	ana->ConnectTo(AddressOf(silent), "Ana");
	EXPECT_TRUE(ana->Shows("didn't respond", 15s));
}

TEST_P(Client, LeavesAServerThatSendsGarbage)
{
	for (const std::string& garbage : {std::string("garbage"), std::string(), std::string(R"({"type":"new_thing"})")})
	{
		QWebSocket& socket = LogIn();
		socket.sendTextMessage(QString::fromStdString(garbage));
		EXPECT_TRUE(ana->Shows("isn't a quiz server")) << garbage;
		EXPECT_TRUE(Closes(socket));
	}
	QWebSocket& socket = LogIn();
	socket.sendBinaryMessage("binary");
	EXPECT_TRUE(ana->Shows("isn't a quiz server"));
	EXPECT_TRUE(Closes(socket));
}

TEST_P(Client, LeavesAServerThatSendsTooMuch)
{
	QWebSocket& socket = LogIn();
	socket.sendTextMessage(QString(static_cast<qsizetype>(kMaxServerMessageBytes) + 1, ' '));
	EXPECT_TRUE(ana->Shows("The connection to the server was lost."));
	EXPECT_TRUE(Closes(socket));
}

TEST_P(Client, ExplainsWhyTheServerRefuses)
{
	const auto refuseWith = [this](ErrorCode code)
	{
		ana->ConnectTo(server.Address(), "Ana");
		QWebSocket& socket = server.Accept();
		EXPECT_TRUE(server.Receive());
		FakeServer::Send(socket, Error{code});
	};
	refuseWith(ErrorCode::BadName);
	EXPECT_TRUE(ana->Shows("The server didn't accept this name."));
	refuseWith(ErrorCode::UnsupportedVersion);
	EXPECT_TRUE(ana->Shows("The server has a different version."));
	refuseWith(ErrorCode::BadMessage);
	EXPECT_TRUE(ana->Shows("Something went wrong."));
}

TEST_P(Client, ReportsALostConnection)
{
	StartGame().abort();
	EXPECT_TRUE(ana->Shows("The connection to the server was lost."));
	StartGame().close(QWebSocketProtocol::CloseCodeGoingAway);
	EXPECT_TRUE(ana->Shows("The server was shut down."));
	StartGame().close();
	EXPECT_TRUE(ana->Shows("The connection to the server was lost."));
}
