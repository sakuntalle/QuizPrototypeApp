#include "DesktopClient.h"
#include "ServerProcess.h"

#include <QTest>

#include <gtest/gtest.h>

TEST(DesktopGame, TwoPlayersPlay)
{
	ServerProcess server;
	DesktopClient ana;
	DesktopClient bogdan;
	ana.Screenshot("1-connect");
	ana.ConnectTo(server.Address(), "Ana");
	EXPECT_TRUE(ana.Shows("Waiting for another player"));
	ana.Screenshot("2-waiting");

	bogdan.ConnectTo(server.Address(), "Bogdan");
	EXPECT_TRUE(ana.Shows("Playing against Bogdan"));
	EXPECT_TRUE(bogdan.Shows("Playing against Ana"));
	EXPECT_TRUE(ana.Shows("What is 2 + 2?"));
	ana.Screenshot("3-question");

	ana.Click("four");
	EXPECT_TRUE(ana.Shows("That's right!"));
	EXPECT_FALSE(ana.CanClick("three"));
	ana.Screenshot("4-right");

	bogdan.Click("three");
	EXPECT_TRUE(bogdan.Shows("That's wrong."));
	bogdan.Screenshot("5-wrong");
	bogdan.Click("four");
	EXPECT_TRUE(bogdan.Shows("That's right!"));
}

TEST(DesktopGame, ThePlayerIsToldWhenTheOpponentClosesTheirWindow)
{
	ServerProcess server;
	DesktopClient ana;
	DesktopClient bogdan;
	ana.ConnectTo(server.Address(), "Ana");
	EXPECT_TRUE(ana.Shows("Waiting"));
	bogdan.ConnectTo(server.Address(), "Bogdan");
	EXPECT_TRUE(ana.Shows("Playing against Bogdan"));
	bogdan.CloseWindow();
	EXPECT_TRUE(ana.Shows("Bogdan left the game"));
	ana.Screenshot("6-left");
}

TEST(DesktopGame, APlayerWhoCancelsIsNotMatched)
{
	ServerProcess server;
	DesktopClient ana;
	DesktopClient bogdan;
	DesktopClient corina;
	ana.ConnectTo(server.Address(), "Ana");
	EXPECT_TRUE(ana.Shows("Waiting"));
	ana.Click("Cancel");
	EXPECT_TRUE(ana.Shows("Your name"));
	QTest::qWait(100); // for the server to notice

	bogdan.ConnectTo(server.Address(), "Bogdan");
	EXPECT_TRUE(bogdan.Shows("Waiting"));
	corina.ConnectTo(server.Address(), "Corina");
	EXPECT_TRUE(bogdan.Shows("Playing against Corina"));
}

TEST(DesktopGame, PlayersCanLeaveAndPlayAgain)
{
	ServerProcess server;
	DesktopClient ana;
	DesktopClient bogdan;
	for (int round = 0; round < 2; ++round)
	{
		ana.ConnectTo(server.Address(), "Ana");
		EXPECT_TRUE(ana.Shows("Waiting"));
		bogdan.ConnectTo(server.Address(), "Bogdan");
		EXPECT_TRUE(ana.Shows("What is 2 + 2?"));
		EXPECT_TRUE(bogdan.Shows("What is 2 + 2?"));
		EXPECT_TRUE(ana.CanClick("four"));
		ana.Click("four");
		EXPECT_TRUE(ana.Shows("That's right!"));
		ana.Click("Leave game");
		EXPECT_TRUE(bogdan.Shows("Ana left the game"));
		bogdan.Click("Leave game");
		EXPECT_TRUE(bogdan.Shows("Your name"));
		QTest::qWait(100);
	}
}

TEST(DesktopGame, WorksWithTheKeyboard)
{
	ServerProcess server;
	DesktopClient ana;
	ana.TypeAtOnce("Ana");
	EXPECT_TRUE(ana.Shows("Ana"));
	ana.Type("Server", server.Address());
	ana.PressEnter();
	EXPECT_TRUE(ana.Shows("Waiting for another player"));
}

TEST(DesktopGame, MistakesAreExplained)
{
	DesktopClient ana;
	ana.Click("Connect");
	EXPECT_TRUE(ana.Shows("Please enter your name."));
	ana.ConnectTo("not an address", "Ana");
	EXPECT_TRUE(ana.Shows("The server address doesn't look right."));
	ana.Screenshot("7-problem");
}

TEST(DesktopGame, SurvivesAServerThatCrashesAndComesBack)
{
	ServerProcess server;
	DesktopClient ana;
	ana.ConnectTo(server.Address(), "Ana");
	EXPECT_TRUE(ana.Shows("Waiting"));
	server.Kill();
	EXPECT_TRUE(ana.Shows("The connection to the server was lost."));

	ana.Click("Connect");
	EXPECT_TRUE(ana.Shows("Can't connect to a quiz server"));

	server.Start();
	ana.Click("Connect");
	EXPECT_TRUE(ana.Shows("Waiting for another player"));
}

#ifndef Q_OS_WIN
TEST(DesktopGame, ThePlayerIsToldWhenTheServerShutsDown)
{
	ServerProcess server;
	DesktopClient ana;
	ana.ConnectTo(server.Address(), "Ana");
	EXPECT_TRUE(ana.Shows("Waiting"));
	server.Stop();
	EXPECT_TRUE(ana.Shows("The server was shut down."));
}
#endif
