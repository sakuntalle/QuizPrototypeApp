#include "Player.h"
#include "ServerProcess.h"

#include <QTest>

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
	// Games between two players, for every combination of clients. Ana always
	// connects first, so it matters who has which.
	class Game : public testing::TestWithParam<std::pair<ClientKind, ClientKind>>
	{
	protected:
		ServerProcess server;
		std::unique_ptr<Player> ana = OpenClient(GetParam().first);
		std::unique_ptr<Player> bogdan = OpenClient(GetParam().second);
	};

	// What doesn't depend on the other player's client.
	class OnePlayer : public testing::TestWithParam<ClientKind>
	{
	protected:
		ServerProcess server;
		std::unique_ptr<Player> ana = OpenClient(GetParam());
	};

	std::vector<std::pair<ClientKind, ClientKind>> Pairs()
	{
		std::vector<std::pair<ClientKind, ClientKind>> pairs;
		for (const ClientKind first : ClientKinds())
		{
			for (const ClientKind second : ClientKinds())
			{
				pairs.emplace_back(first, second);
			}
		}
		return pairs;
	}
}

INSTANTIATE_TEST_SUITE_P(EndToEnd, Game, testing::ValuesIn(Pairs()), [](const auto& test)
{
	return NameOf(test.param.first) + "And" + NameOf(test.param.second);
});
INSTANTIATE_TEST_SUITE_P(EndToEnd, OnePlayer, testing::ValuesIn(ClientKinds()), [](const auto& test) { return NameOf(test.param); });

TEST_P(Game, TwoPlayersPlay)
{
	ana->Screenshot("1-connect");
	ana->ConnectTo(server.Address(), "Ana");
	EXPECT_TRUE(ana->Shows("Waiting for another player"));
	ana->Screenshot("2-waiting");

	bogdan->ConnectTo(server.Address(), "Bogdan");
	EXPECT_TRUE(ana->Shows("Playing against Bogdan"));
	EXPECT_TRUE(bogdan->Shows("Playing against Ana"));
	EXPECT_TRUE(ana->Shows("What is 2 + 2?"));
	ana->Screenshot("3-question");

	ana->Click("four");
	EXPECT_TRUE(ana->Shows("That's right!"));
	EXPECT_FALSE(ana->CanClick("three"));
	ana->Screenshot("4-right");

	bogdan->Click("three");
	EXPECT_TRUE(bogdan->Shows("That's wrong."));
	bogdan->Screenshot("5-wrong");
	bogdan->Click("four");
	EXPECT_TRUE(bogdan->Shows("That's right!"));
}

TEST_P(Game, ThePlayerIsToldWhenTheOpponentClosesTheirWindow)
{
	ana->ConnectTo(server.Address(), "Ana");
	EXPECT_TRUE(ana->Shows("Waiting"));
	bogdan->ConnectTo(server.Address(), "Bogdan");
	EXPECT_TRUE(ana->Shows("Playing against Bogdan"));
	bogdan->CloseWindow();
	EXPECT_TRUE(ana->Shows("Bogdan left the game"));
	ana->Screenshot("6-left");
}

TEST_P(Game, APlayerWhoCancelsIsNotMatched)
{
	const std::unique_ptr<Player> corina = OpenClient(GetParam().first);
	ana->ConnectTo(server.Address(), "Ana");
	EXPECT_TRUE(ana->Shows("Waiting"));
	ana->Click("Cancel");
	EXPECT_TRUE(ana->Shows("Your name"));
	QTest::qWait(100); // for the server to notice

	bogdan->ConnectTo(server.Address(), "Bogdan");
	EXPECT_TRUE(bogdan->Shows("Waiting"));
	corina->ConnectTo(server.Address(), "Corina");
	EXPECT_TRUE(bogdan->Shows("Playing against Corina"));
}

TEST_P(Game, PlayersCanLeaveAndPlayAgain)
{
	for (int round = 0; round < 2; ++round)
	{
		ana->ConnectTo(server.Address(), "Ana");
		EXPECT_TRUE(ana->Shows("Waiting"));
		bogdan->ConnectTo(server.Address(), "Bogdan");
		EXPECT_TRUE(ana->Shows("What is 2 + 2?"));
		EXPECT_TRUE(bogdan->Shows("What is 2 + 2?"));
		EXPECT_TRUE(ana->CanClick("four"));
		ana->Click("four");
		EXPECT_TRUE(ana->Shows("That's right!"));
		ana->Click("Leave game");
		EXPECT_TRUE(bogdan->Shows("Ana left the game"));
		bogdan->Click("Leave game");
		EXPECT_TRUE(bogdan->Shows("Your name"));
		QTest::qWait(100);
	}
}

// The web client suggests the computer that its page came from.
TEST_P(OnePlayer, SuggestsAServer)
{
	EXPECT_TRUE(ana->Shows(GetParam() == ClientKind::Web ? "127.0.0.1" : "localhost"));
}

TEST_P(OnePlayer, WorksWithTheKeyboard)
{
	ana->TypeAtOnce("Ana");
	EXPECT_TRUE(ana->Shows("Ana"));
	ana->Type("Server", server.Address());
	ana->PressEnter();
	EXPECT_TRUE(ana->Shows("Waiting for another player"));
}

TEST_P(OnePlayer, MistakesAreExplained)
{
	ana->Click("Connect");
	EXPECT_TRUE(ana->Shows("Please enter your name."));
	ana->ConnectTo("not an address", "Ana");
	EXPECT_TRUE(ana->Shows("The server address doesn't look right."));
	ana->Screenshot("7-problem");
}

TEST_P(OnePlayer, SurvivesAServerThatCrashesAndComesBack)
{
	ana->ConnectTo(server.Address(), "Ana");
	EXPECT_TRUE(ana->Shows("Waiting"));
	server.Kill();
	EXPECT_TRUE(ana->Shows("The connection to the server was lost."));

	ana->Click("Connect");
	EXPECT_TRUE(ana->Shows("Can't connect to a quiz server"));

	server.Start();
	ana->Click("Connect");
	EXPECT_TRUE(ana->Shows("Waiting for another player"));
}

#ifndef Q_OS_WIN
TEST_P(OnePlayer, ThePlayerIsToldWhenTheServerShutsDown)
{
	ana->ConnectTo(server.Address(), "Ana");
	EXPECT_TRUE(ana->Shows("Waiting"));
	server.Stop();
	EXPECT_TRUE(ana->Shows("The server was shut down."));
}
#endif
