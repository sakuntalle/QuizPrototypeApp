#include "FakeServer.h"

#include "client/GameClient.h"

#include <QTcpServer>
#include <QTcpSocket>

#include <gmock/gmock.h>

#include <chrono>
#include <ostream>
#include <string>

using namespace quiz::protocol;
using namespace std::chrono_literals;
using quiz::GameClient;
using State = GameClient::State;
using AnswerState = GameClient::AnswerState;

// Makes failed tests readable.
void PrintTo(const QString& text, std::ostream* output)
{
	*output << '"' << text.toStdString() << '"';
}

namespace
{
	const GameStarted kGame{{"Bogdan", "Corina"}, "What is 2 + 2?", {"3", "4", "5", "6"}};

	class GameClientTest : public testing::Test
	{
	protected:
		// Waits for the client to get there.
		[[nodiscard]] bool Reaches(State state)
		{
			return QTest::qWaitFor([&] { return m_client.state() == state; });
		}

		[[nodiscard]] bool Reaches(AnswerState state)
		{
			return QTest::qWaitFor([&] { return m_client.answerState() == state; });
		}

		QWebSocket& LogIn()
		{
			m_client.connectToServer(m_server.Address(), "Ana");
			QWebSocket& socket = m_server.Accept();
			EXPECT_EQ(m_server.Receive(), ClientMessage{Login{"Ana"}});
			FakeServer::Send(socket, LoggedIn{});
			EXPECT_TRUE(Reaches(State::Waiting));
			return socket;
		}

		QWebSocket& StartGame()
		{
			QWebSocket& socket = LogIn();
			FakeServer::Send(socket, kGame);
			EXPECT_TRUE(Reaches(State::Playing));
			return socket;
		}

		// Expects the connection to end with a message for the player.
		void ExpectProblem(const QString& part)
		{
			EXPECT_TRUE(Reaches(State::Disconnected));
			EXPECT_TRUE(m_client.problem().contains(part)) << m_client.problem().toStdString();
		}

		FakeServer m_server;
		GameClient m_client;
	};
}

TEST_F(GameClientTest, StartsDisconnected)
{
	EXPECT_EQ(m_client.state(), State::Disconnected);
	EXPECT_EQ(m_client.problem(), QString());
}

TEST_F(GameClientTest, PlaysAGame)
{
	QWebSocket& socket = StartGame();
	EXPECT_EQ(m_client.question(), "What is 2 + 2?");
	EXPECT_EQ(m_client.options(), QStringList({"3", "4", "5", "6"}));
	EXPECT_EQ(m_client.opponents(), QStringList({"Bogdan", "Corina"}));
	EXPECT_EQ(m_client.answerState(), AnswerState::None);

	m_client.answer(0);
	EXPECT_EQ(m_client.answerState(), AnswerState::Checking);
	EXPECT_EQ(m_client.chosenOption(), 0);
	EXPECT_EQ(m_server.Receive(), ClientMessage{Answer{0}});
	FakeServer::Send(socket, AnswerChecked{false});
	EXPECT_TRUE(Reaches(AnswerState::Wrong));

	m_client.answer(1);
	EXPECT_EQ(m_server.Receive(), ClientMessage{Answer{1}});
	FakeServer::Send(socket, AnswerChecked{true});
	EXPECT_TRUE(Reaches(AnswerState::Right));
	EXPECT_EQ(m_client.chosenOption(), 1);
}

TEST_F(GameClientTest, SendsNoAnswerThatMakesNoSense)
{
	m_client.answer(1);
	QWebSocket& socket = StartGame();
	m_client.answer(-1);
	m_client.answer(4);
	EXPECT_EQ(m_client.answerState(), AnswerState::None);

	m_client.answer(2);
	m_client.answer(3); // still waiting for the first result
	EXPECT_EQ(m_server.Receive(), ClientMessage{Answer{2}});
	FakeServer::Send(socket, AnswerChecked{true});
	EXPECT_TRUE(Reaches(AnswerState::Right));
	m_client.answer(0); // already right
	QTest::qWait(50);
	EXPECT_TRUE(m_server.HasReceivedNothingMore());
}

TEST_F(GameClientTest, ShowsWhoLeft)
{
	QWebSocket& socket = StartGame();
	FakeServer::Send(socket, OpponentLeft{"Bogdan"});
	EXPECT_TRUE(QTest::qWaitFor([&] { return !m_client.leftOpponents().isEmpty(); }));
	EXPECT_EQ(m_client.leftOpponents(), QStringList({"Bogdan"}));
	EXPECT_EQ(m_client.opponents(), QStringList({"Corina"}));
	EXPECT_EQ(m_client.state(), State::Playing);
}

TEST_F(GameClientTest, LeavingClosesTheConnection)
{
	QWebSocket& socket = StartGame();
	m_client.leave();
	EXPECT_EQ(m_client.state(), State::Disconnected);
	EXPECT_EQ(m_client.problem(), QString());
	EXPECT_TRUE(QTest::qWaitFor([&] { return socket.state() == QAbstractSocket::UnconnectedState; }));
}

TEST_F(GameClientTest, CanPlayAgain)
{
	QWebSocket& first = StartGame();
	FakeServer::Send(first, OpponentLeft{"Bogdan"});
	m_client.answer(0);
	EXPECT_TRUE(m_server.Receive());
	m_client.leave();

	StartGame();
	EXPECT_EQ(m_client.answerState(), AnswerState::None);
	EXPECT_EQ(m_client.chosenOption(), -1);
	EXPECT_EQ(m_client.leftOpponents(), QStringList());
}

TEST_F(GameClientTest, IgnoresMessagesAtTheWrongTime)
{
	QWebSocket& socket = LogIn();
	FakeServer::Send(socket, AnswerChecked{true});
	FakeServer::Send(socket, OpponentLeft{"Nobody"});
	FakeServer::Send(socket, LoggedIn{});
	FakeServer::Send(socket, kGame);
	EXPECT_TRUE(Reaches(State::Playing));
	EXPECT_EQ(m_client.answerState(), AnswerState::None);
	EXPECT_EQ(m_client.leftOpponents(), QStringList());
}

TEST_F(GameClientTest, ChecksTheNameBeforeConnecting)
{
	for (const QString& name : {QString(), QString("  "), QString(65, 'a'), QString(40, QChar(0x021B))}) // ț takes two bytes
	{
		m_client.connectToServer(m_server.Address(), name);
		EXPECT_EQ(m_client.state(), State::Disconnected);
		EXPECT_TRUE(m_client.problem().contains("name")) << m_client.problem().toStdString();
	}
	m_client.connectToServer(m_server.Address(), "  Ana  ");
	m_server.Accept();
	EXPECT_EQ(m_server.Receive(), ClientMessage{Login{"Ana"}});
}

TEST_F(GameClientTest, ChecksTheAddressBeforeConnecting)
{
	for (const char* address : {"", " ", ":2016", "local host", "localhost:port", "localhost:99999", "http://localhost", "localhost/quiz", "me@localhost"})
	{
		m_client.connectToServer(address, "Ana");
		EXPECT_EQ(m_client.state(), State::Disconnected) << address;
		EXPECT_TRUE(m_client.problem().contains("address")) << address;
		m_client.leave();
	}
}

TEST_F(GameClientTest, ReportsWhenNobodyListens)
{
	QTcpServer unused;
	ASSERT_TRUE(unused.listen(QHostAddress::LocalHost));
	const QString address = QString("127.0.0.1:%1").arg(unused.serverPort());
	unused.close();
	m_client.connectToServer(address, "Ana");
	ExpectProblem("Can't connect");
}

TEST_F(GameClientTest, ReportsAnUnknownHost)
{
	m_client.connectToServer("no-such-host.invalid", "Ana");
	ExpectProblem("Can't connect");
}

// Such as a web server.
TEST_F(GameClientTest, ReportsAServerThatSpeaksSomethingElse)
{
	QTcpServer other;
	ASSERT_TRUE(other.listen(QHostAddress::LocalHost));
	QObject::connect(&other, &QTcpServer::newConnection, &other, [&other]
	{
		other.nextPendingConnection()->write("HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nhi");
	});
	m_client.connectToServer(QString("127.0.0.1:%1").arg(other.serverPort()), "Ana");
	ExpectProblem("Can't connect");
}

TEST_F(GameClientTest, GivesUpOnAServerThatNeverResponds)
{
	m_client.setTimeouts({.connect = 100ms});

	QTcpServer silent;
	ASSERT_TRUE(silent.listen(QHostAddress::LocalHost));
	m_client.connectToServer(QString("127.0.0.1:%1").arg(silent.serverPort()), "Ana");
	ExpectProblem("didn't respond");

	// This one accepts the connection, but not the login.
	m_client.connectToServer(m_server.Address(), "Ana");
	m_server.Accept();
	ExpectProblem("didn't respond");
}

TEST_F(GameClientTest, LeavesAServerThatSendsGarbage)
{
	for (const std::string& garbage : {std::string("garbage"), std::string(), std::string(R"({"type":"new_thing"})"), Serialize(ClientMessage{Answer{1}})})
	{
		QWebSocket& socket = LogIn();
		socket.sendTextMessage(QString::fromStdString(garbage));
		ExpectProblem("isn't a quiz server");
	}

	QWebSocket& socket = LogIn();
	socket.sendBinaryMessage("binary");
	ExpectProblem("isn't a quiz server");
}

TEST_F(GameClientTest, LeavesAServerThatSendsTooMuch)
{
	QWebSocket& socket = LogIn();
	socket.sendTextMessage(QString(static_cast<qsizetype>(kMaxServerMessageBytes) + 1, ' '));
	ExpectProblem("lost");
}

TEST_F(GameClientTest, ExplainsWhyTheServerRefuses)
{
	const auto refuseWith = [this](ErrorCode code)
	{
		m_client.connectToServer(m_server.Address(), "Ana");
		QWebSocket& socket = m_server.Accept();
		EXPECT_TRUE(m_server.Receive());
		FakeServer::Send(socket, Error{code});
	};
	refuseWith(ErrorCode::BadName);
	ExpectProblem("name");
	refuseWith(ErrorCode::UnsupportedVersion);
	ExpectProblem("version");
	refuseWith(ErrorCode::BadMessage);
	ExpectProblem("connect again");
}

TEST_F(GameClientTest, ReportsALostConnection)
{
	StartGame().abort();
	ExpectProblem("lost");
	StartGame().close();
	ExpectProblem("lost");
	StartGame().close(QWebSocketProtocol::CloseCodeGoingAway);
	ExpectProblem("shut down");
}

// Such as when the Wi-Fi goes away: nothing closes the connection.
TEST_F(GameClientTest, NoticesAServerThatStopsResponding)
{
	m_client.setTimeouts({.ping = 100ms});
	QWebSocket& socket = LogIn();
	QTest::qWait(500);
	EXPECT_EQ(m_client.state(), State::Waiting) << "a server that answers pings was dropped";

	// The server no longer hears anything, so it can't answer.
	for (QObject* child : socket.children())
	{
		child->blockSignals(true);
	}
	ExpectProblem("lost");
}
