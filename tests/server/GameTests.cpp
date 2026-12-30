#include "RunningServer.h"
#include "TestClient.h"
#include "tests/Printing.h"

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace quiz::protocol;

namespace
{
	[[nodiscard]] ServerMessage GameAgainst(std::vector<std::string> opponents)
	{
		return GameStarted{.opponents = std::move(opponents), .question = kQuestion.text, .options = kQuestion.options};
	}
}

TEST_CASE("Two players meet and answer", "[server-game]")
{
	RunningServer server;
	TestClient ana(server.Port(), "Ana");
	TestClient bogdan(server.Port(), "Bogdan");
	CHECK(ana.Receive() == GameAgainst({"Bogdan"}));
	CHECK(bogdan.Receive() == GameAgainst({"Ana"}));

	ana.Send(Answer{1});
	CHECK(ana.Receive() == ServerMessage{AnswerChecked{true}});
	bogdan.Send(Answer{0});
	CHECK(bogdan.Receive() == ServerMessage{AnswerChecked{false}});
}

TEST_CASE("Ten players play one game", "[server-game]")
{
	RunningServer server({}, 10);
	std::vector<std::unique_ptr<TestClient>> players;
	for (int i = 0; i < 10; ++i)
	{
		players.push_back(std::make_unique<TestClient>(server.Port(), std::to_string(i)));
	}
	CHECK(players[0]->Receive() == GameAgainst({"1", "2", "3", "4", "5", "6", "7", "8", "9"}));
	CHECK(players[9]->Receive() == GameAgainst({"0", "1", "2", "3", "4", "5", "6", "7", "8"}));
}

TEST_CASE("The opponent is told when a player leaves", "[server-game]")
{
	RunningServer server;
	for (const bool politely : {true, false})
	{
		TestClient ana(server.Port(), "Ana");
		TestClient bogdan(server.Port(), "Bogdan");
		CHECK(ana.Receive() == GameAgainst({"Bogdan"}));
		CHECK(bogdan.Receive() == GameAgainst({"Ana"}));

		politely ? bogdan.Close() : bogdan.Drop();
		CHECK(ana.Receive() == ServerMessage{OpponentForfeit{"Bogdan"}});
		ana.Close();
	}
}

// The old server didn't notice when a waiting player left, and stopped
// accepting players when a connection was reset.
TEST_CASE("A player who left is not matched", "[server-game]")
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
		CHECK(ana.Receive() == GameAgainst({"Bogdan"}));
		CHECK(bogdan.Receive() == GameAgainst({"Ana"}));
		ana.Close();
		CHECK(bogdan.Receive() == ServerMessage{OpponentForfeit{"Ana"}});
		bogdan.Close();
	}
}

// The old server crashed with about eight players.
TEST_CASE("Many players play at the same time", "[server-game]")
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
		CHECK(players[i]->Receive() == GameAgainst({std::to_string(i ^ 1)}));
		players[i]->Send(Answer{1});
	}
	for (const auto& player : players)
	{
		CHECK(player->Receive() == ServerMessage{AnswerChecked{true}});
	}
}
