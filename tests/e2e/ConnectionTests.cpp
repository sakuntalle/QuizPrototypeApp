#include "FakeServer.h"
#include "Player.h"

#include "tests/MessageText.h"
#include "tests/Printing.h"

#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <memory>
#include <string>
#include <tuple>

using namespace quiz::protocol;
using namespace std::chrono_literals;

// What players see when a server does unusual things, or they do.
namespace
{
	const GameStarted kGame{
		.opponents = {"Bogdan", "Corina"},
		.question = "What is 2 + 2?",
		.options = {"three", "four", "five", "six"},
	};

	class Client
	{
	protected:
		[[nodiscard]] QWebSocket& LogIn()
		{
			ana->ConnectTo(server.Address(), "Ana");
			QWebSocket& socket = server.Accept();
			CHECK(server.Receive() == ClientMessage{Login{"Ana"}});
			FakeServer::Send(socket, LoggedIn{});
			CHECK(ana->Shows("Waiting for another player"));
			return socket;
		}

		[[nodiscard]] QWebSocket& StartGame()
		{
			QWebSocket& socket = LogIn();
			FakeServer::Send(socket, kGame);
			CHECK(ana->Shows("What is 2 + 2?"));
			return socket;
		}

		FakeServer server;
		std::unique_ptr<Player> ana = OpenClient(ClientsToTest().first);
	};

	[[nodiscard]] bool Closes(const QWebSocket& socket)
	{
		return QTest::qWaitFor([&] { return socket.state() == QAbstractSocket::UnconnectedState; });
	}

	[[nodiscard]] QString AddressOf(const QTcpServer& server)
	{
		return QString("127.0.0.1:%1").arg(server.serverPort());
	}
}

TEST_CASE_METHOD(Client, "One answer is sent at a time")
{
	QWebSocket& socket = StartGame();
	CHECK(ana->Shows("Playing against Bogdan, Corina"));
	ana->Click("five");
	CHECK(server.Receive() == ClientMessage{Answer{2}});
	CHECK_FALSE(ana->CanClick("four")); // the server hasn't checked the first answer yet
	FakeServer::Send(socket, AnswerChecked{false});
	CHECK(ana->Shows("That's wrong."));

	ana->Click("four");
	CHECK(server.Receive() == ClientMessage{Answer{1}});
	FakeServer::Send(socket, AnswerChecked{true});
	CHECK(ana->Shows("That's right!"));
	CHECK_FALSE(ana->CanClick("six"));
	CHECK(server.HasReceivedNothingMore());
}

TEST_CASE_METHOD(Client, "The client shows who left and who is still there")
{
	QWebSocket& socket = StartGame();
	FakeServer::Send(socket, OpponentForfeit{"Bogdan"});
	CHECK(ana->Shows("Bogdan left the game"));
	CHECK(ana->Shows("Playing against Corina"));
	CHECK(ana->CanClick("four"));
}

TEST_CASE_METHOD(Client, "Leaving closes the connection")
{
	const QWebSocket& socket = StartGame();
	ana->Click("Leave game");
	CHECK(ana->Shows("Your name"));
	CHECK(Closes(socket));
}

TEST_CASE_METHOD(Client, "Nothing is left of the last game")
{
	QWebSocket& first = StartGame();
	FakeServer::Send(first, OpponentForfeit{"Bogdan"});
	CHECK(ana->Shows("Bogdan left the game"));
	ana->Click("five");
	CHECK(server.Receive() == ClientMessage{Answer{2}});
	FakeServer::Send(first, AnswerChecked{false});
	CHECK(ana->Shows("That's wrong."));
	ana->Click("Leave game");
	CHECK(ana->Shows("Your name"));

	std::ignore = StartGame();
	CHECK(ana->Shows("Playing against Bogdan, Corina"));
	CHECK_FALSE(ana->Shows("left the game", 0ms));
	CHECK_FALSE(ana->Shows("That's wrong.", 0ms));
	CHECK(ana->CanClick("five"));
}

TEST_CASE_METHOD(Client, "Messages at the wrong time are ignored")
{
	QWebSocket& socket = LogIn();
	FakeServer::Send(socket, AnswerChecked{true});
	FakeServer::Send(socket, OpponentForfeit{"Nobody"});
	FakeServer::Send(socket, LoggedIn{});
	FakeServer::Send(socket, kGame);
	CHECK(ana->Shows("What is 2 + 2?"));
	CHECK_FALSE(ana->Shows("That's right!", 0ms));
	CHECK_FALSE(ana->Shows("left the game", 0ms));
}

TEST_CASE_METHOD(Client, "The name is checked before connecting")
{
	for (const char* name : {"", "  "})
	{
		CAPTURE(name);
		ana->ConnectTo(server.Address(), name);
		CHECK(ana->Shows("Please enter your name."));
		ana->ConnectTo("", "Ana"); // replaces the message
		CHECK(ana->Shows("The server address doesn't look right."));
	}
	// As many letters as fit, but each takes three bytes.
	ana->ConnectTo(server.Address(), QString(32, QChar(0x65E5)));
	CHECK(ana->Shows("This name is too long."));
	CHECK(server.HasNoClient());
}

TEST_CASE_METHOD(Client, "Names may have any letters, and lose the spaces around them")
{
	ana->ConnectTo(server.Address(), QString::fromUtf8("  Ștefan 日本  "));
	std::ignore = server.Accept();
	CHECK(server.Receive() == ClientMessage{Login{"Ștefan 日本"}});
}

TEST_CASE_METHOD(Client, "The address is checked before connecting")
{
	for (const char* address : {"", " ", ":2016", "local host", "localhost:port", "localhost:99999", "http://localhost", "localhost/quiz", "me@localhost"})
	{
		CAPTURE(address);
		ana->ConnectTo(address, "Ana");
		CHECK(ana->Shows("The server address doesn't look right."));
		ana->ConnectTo(address, " "); // replaces the message
		CHECK(ana->Shows("Please enter your name."));
	}
}

TEST_CASE_METHOD(Client, "Servers that can't be used are reported")
{
	QTcpServer other;
	REQUIRE(other.listen(QHostAddress::LocalHost));
	const QString address = AddressOf(other);
	// Such as a web server.
	QObject::connect(&other, &QTcpServer::newConnection, &other, [&other]
	{
		other.nextPendingConnection()->write("HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nhi");
	});
	ana->ConnectTo(address, "Ana");
	CHECK(ana->Shows("Can't connect to a quiz server at " + address));

	ana->ConnectTo("no-such-host.invalid", "Ana");
	CHECK(ana->Shows("Can't connect to a quiz server at no-such-host.invalid", 20s));

	other.close(); // so nobody listens
	ana->ConnectTo(address, "Ana");
	CHECK(ana->Shows("Can't connect to a quiz server at " + address));
}

TEST_CASE_METHOD(Client, "The client gives up on a server that never responds")
{
	QTcpServer silent;
	REQUIRE(silent.listen(QHostAddress::LocalHost));
	ana->ConnectTo(AddressOf(silent), "Ana");
	CHECK(ana->Shows("didn't respond", 15s));
}

TEST_CASE_METHOD(Client, "The client gives up on a server that never answers the login")
{
	ana->ConnectTo(server.Address(), "Ana");
	const QWebSocket& socket = server.Accept();
	CHECK(server.Receive() == ClientMessage{Login{"Ana"}});
	CHECK(ana->Shows("didn't respond", 15s));
	CHECK(Closes(socket));
}

TEST_CASE_METHOD(Client, "The client leaves a server that sends garbage")
{
	for (const std::string& garbage : {std::string("garbage"), std::string(), MessageText("new_thing"), Serialize(ClientMessage{Answer{1}})})
	{
		CAPTURE(garbage);
		QWebSocket& socket = LogIn();
		socket.sendTextMessage(QString::fromStdString(garbage));
		CHECK(ana->Shows("isn't a quiz server"));
		CHECK(Closes(socket));
	}
	QWebSocket& socket = LogIn();
	socket.sendBinaryMessage("binary");
	CHECK(ana->Shows("isn't a quiz server"));
	CHECK(Closes(socket));
}

TEST_CASE_METHOD(Client, "The client leaves a server that sends too much")
{
	QWebSocket& socket = LogIn();
	socket.sendTextMessage(QString(static_cast<qsizetype>(kMaxServerMessageBytes) + 1, ' '));
	CHECK(ana->Shows("The connection to the server was lost."));
	CHECK(Closes(socket));
}

TEST_CASE_METHOD(Client, "The client explains why the server refuses")
{
	const auto refuseWith = [this](ErrorCode code)
	{
		ana->ConnectTo(server.Address(), "Ana");
		QWebSocket& socket = server.Accept();
		CHECK(server.Receive());
		FakeServer::Send(socket, Error{code});
	};
	refuseWith(ErrorCode::BadName);
	CHECK(ana->Shows("The server didn't accept this name."));
	refuseWith(ErrorCode::UnsupportedVersion);
	CHECK(ana->Shows("The server has a different version."));
	refuseWith(ErrorCode::InvalidMessage);
	CHECK(ana->Shows("Something went wrong."));
}

TEST_CASE_METHOD(Client, "A lost connection is reported")
{
	StartGame().abort();
	CHECK(ana->Shows("The connection to the server was lost."));
	StartGame().close(QWebSocketProtocol::CloseCodeGoingAway);
	CHECK(ana->Shows("The server was shut down."));
	StartGame().close();
	CHECK(ana->Shows("The connection to the server was lost."));
}

// Such as when the Wi-Fi goes away: nothing closes the connection.
TEST_CASE_METHOD(Client, "The client notices a server that stops responding")
{
	QWebSocket& socket = StartGame();
	for (int i = 0; i < 8; ++i)
	{
		FakeServer::Send(socket, KeepAlive{500ms});
		QTest::qWait(500);
	}
	// Longer than the client waits for a sign of life, and it got one in time.
	CHECK(ana->Shows("What is 2 + 2?", 0ms));
	CHECK(ana->Shows("The connection to the server was lost."));
	CHECK(Closes(socket));
}
