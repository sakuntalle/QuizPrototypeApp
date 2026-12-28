#include "RunningServer.h"
#include "TestClient.h"

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace quiz::protocol;

namespace
{
	ServerMessage Game(std::vector<std::string> opponents)
	{
		return GameStarted{std::move(opponents), kQuestion.text, kQuestion.options};
	}
}

TEST(Game, TwoPlayersMeetAndAnswer)
{
	RunningServer server;
	TestClient ana(server.Port(), "Ana");
	TestClient bogdan(server.Port(), "Bogdan");
	EXPECT_EQ(ana.Receive(), Game({"Bogdan"}));
	EXPECT_EQ(bogdan.Receive(), Game({"Ana"}));

	ana.Send(Answer{1});
	EXPECT_EQ(ana.Receive(), ServerMessage{AnswerChecked{true}});
	bogdan.Send(Answer{0});
	EXPECT_EQ(bogdan.Receive(), ServerMessage{AnswerChecked{false}});
}

TEST(Game, TenPlayersShareALobby)
{
	RunningServer server({}, 10);
	std::vector<std::unique_ptr<TestClient>> players;
	for (int i = 0; i < 10; ++i)
	{
		players.push_back(std::make_unique<TestClient>(server.Port(), std::to_string(i)));
	}
	EXPECT_EQ(players[0]->Receive(), Game({"1", "2", "3", "4", "5", "6", "7", "8", "9"}));
	EXPECT_EQ(players[9]->Receive(), Game({"0", "1", "2", "3", "4", "5", "6", "7", "8"}));
}

TEST(Game, TheOpponentIsToldWhenAPlayerLeaves)
{
	RunningServer server;
	for (const bool politely : {true, false})
	{
		TestClient ana(server.Port(), "Ana");
		TestClient bogdan(server.Port(), "Bogdan");
		EXPECT_EQ(ana.Receive(), Game({"Bogdan"}));
		EXPECT_EQ(bogdan.Receive(), Game({"Ana"}));

		politely ? bogdan.Close() : bogdan.Drop();
		EXPECT_EQ(ana.Receive(), ServerMessage{OpponentLeft{"Bogdan"}});
		ana.Close();
	}
}

// The old server didn't notice when a waiting player left, and stopped
// accepting players when a connection was reset.
TEST(Game, APlayerWhoLeftIsNotMatched)
{
	RunningServer server;
	for (const bool politely : {true, false})
	{
		TestClient gone(server.Port(), "Gone");
		politely ? gone.Close() : gone.Drop();
		// The server learns of a reset connection only a moment later.
		std::this_thread::sleep_for(std::chrono::milliseconds(100));

		TestClient ana(server.Port(), "Ana");
		TestClient bogdan(server.Port(), "Bogdan");
		EXPECT_EQ(ana.Receive(), Game({"Bogdan"}));
		EXPECT_EQ(bogdan.Receive(), Game({"Ana"}));
		ana.Close();
		EXPECT_EQ(bogdan.Receive(), ServerMessage{OpponentLeft{"Ana"}});
		bogdan.Close();
	}
}

// The old server crashed with about eight players.
TEST(Game, ManyPlayersPlayAtTheSameTime)
{
	RunningServer server;
	std::vector<std::unique_ptr<TestClient>> players;
	for (int i = 0; i < 200; ++i)
	{
		players.push_back(std::make_unique<TestClient>(server.Port(), std::to_string(i)));
	}
	for (int i = 0; i < 200; ++i)
	{
		// Neighbours play together: 0 and 1, 2 and 3, ...
		EXPECT_EQ(players[i]->Receive(), Game({std::to_string(i ^ 1)}));
		players[i]->Send(Answer{1});
	}
	for (const auto& player : players)
	{
		EXPECT_EQ(player->Receive(), ServerMessage{AnswerChecked{true}});
	}
}
