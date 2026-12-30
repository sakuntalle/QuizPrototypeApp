#include "core/GameHub.h"
#include "tests/Printing.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <random>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using namespace quiz;
using protocol::AnswerChecked;
using protocol::Error;
using protocol::ErrorCode;
using protocol::GameStarted;
using protocol::LoggedIn;
using protocol::OpponentForfeit;
using Catch::Matchers::ContainsSubstring;

template <>
struct Catch::StringMaker<Outgoing>
{
	[[nodiscard]] static std::string convert(const Outgoing& outgoing)
	{
		return "to " + Catch::Detail::stringify(outgoing.to) + ": " + Catch::Detail::stringify(outgoing.message);
	}
};

namespace
{
	using Messages = std::vector<Outgoing>;

	const Question kQuestion{.text = "What is 2 + 2?", .options = {"3", "4", "5", "6"}, .correctOption = 1};

	GameHub MakeHub(std::size_t playersPerGame = 2, std::vector<Question> questions = {kQuestion})
	{
		return GameHub::Create(std::move(questions), {.playersPerGame = playersPerGame, .seed = 2016}).value();
	}

	[[nodiscard]] GameStarted GameAgainst(std::vector<std::string> opponents)
	{
		return {.opponents = std::move(opponents), .question = kQuestion.text, .options = kQuestion.options};
	}
}

TEST_CASE("The first player waits", "[game-hub]")
{
	GameHub hub = MakeHub();
	const auto [ana, messages] = hub.Join("Ana");
	CHECK(messages == Messages{Outgoing{.to = ana, .message = LoggedIn{}}});
	CHECK(hub.GameCount() == 0);
}

TEST_CASE("The second player starts a game", "[game-hub]")
{
	GameHub hub = MakeHub();
	const PlayerId ana = hub.Join("Ana").player;
	const auto [bogdan, messages] = hub.Join("Bogdan");
	CHECK(messages == Messages{
		Outgoing{.to = bogdan, .message = LoggedIn{}},
		Outgoing{.to = ana, .message = GameAgainst({"Bogdan"})},
		Outgoing{.to = bogdan, .message = GameAgainst({"Ana"})}});
	CHECK(hub.GameCount() == 1);
}

TEST_CASE("Only the answering player is told if they are right", "[game-hub]")
{
	GameHub hub = MakeHub();
	const PlayerId ana = hub.Join("Ana").player;
	const PlayerId bogdan = hub.Join("Bogdan").player;
	CHECK(hub.Answer(ana, 1) == Messages{Outgoing{.to = ana, .message = AnswerChecked{true}}});
	CHECK(hub.Answer(bogdan, 0) == Messages{Outgoing{.to = bogdan, .message = AnswerChecked{false}}});
	CHECK(hub.Answer(bogdan, 99) == Messages{Outgoing{.to = bogdan, .message = AnswerChecked{false}}});
}

TEST_CASE("Answers outside a game are rejected", "[game-hub]")
{
	GameHub hub = MakeHub();
	const PlayerId ana = hub.Join("Ana").player;
	CHECK(hub.Answer(ana, 1) == Messages{Outgoing{.to = ana, .message = Error{ErrorCode::NotInGame}}});

	constexpr PlayerId stranger{999};
	CHECK(hub.Answer(stranger, 1) == Messages{Outgoing{.to = stranger, .message = Error{ErrorCode::NotInGame}}});
}

TEST_CASE("A game can have more than two players", "[game-hub]")
{
	GameHub hub = MakeHub(3);
	const PlayerId ana = hub.Join("Ana").player;
	const PlayerId bogdan = hub.Join("Bogdan").player;
	CHECK(hub.GameCount() == 0);
	const auto [corina, messages] = hub.Join("Corina");
	CHECK(messages == Messages{
		Outgoing{.to = corina, .message = LoggedIn{}},
		Outgoing{.to = ana, .message = GameAgainst({"Bogdan", "Corina"})},
		Outgoing{.to = bogdan, .message = GameAgainst({"Ana", "Corina"})},
		Outgoing{.to = corina, .message = GameAgainst({"Ana", "Bogdan"})}});
}

// The old server left the other player waiting without a word.
TEST_CASE("The others are told when a player leaves", "[game-hub]")
{
	GameHub hub = MakeHub(3);
	const PlayerId ana = hub.Join("Ana").player;
	const PlayerId bogdan = hub.Join("Bogdan").player;
	const PlayerId corina = hub.Join("Corina").player;
	CHECK(hub.Leave(bogdan) == Messages{
		Outgoing{.to = ana, .message = OpponentForfeit{"Bogdan"}},
		Outgoing{.to = corina, .message = OpponentForfeit{"Bogdan"}}});
	CHECK(hub.Answer(ana, 1) == Messages{Outgoing{.to = ana, .message = AnswerChecked{true}}});
}

// The old server could pair a new player with one who was already gone.
TEST_CASE("Players who left are not matched", "[game-hub]")
{
	GameHub hub = MakeHub();
	CHECK(hub.Leave(hub.Join("Ana").player) == Messages{});
	const PlayerId bogdan = hub.Join("Bogdan").player;
	CHECK(hub.GameCount() == 0);
	const auto [corina, messages] = hub.Join("Corina");
	CHECK(messages == Messages{
		Outgoing{.to = corina, .message = LoggedIn{}},
		Outgoing{.to = bogdan, .message = GameAgainst({"Corina"})},
		Outgoing{.to = corina, .message = GameAgainst({"Bogdan"})}});
}

TEST_CASE("Leaving twice does nothing", "[game-hub]")
{
	GameHub hub = MakeHub();
	const PlayerId ana = hub.Join("Ana").player;
	const PlayerId bogdan = hub.Join("Bogdan").player;
	CHECK(hub.Leave(ana) == Messages{Outgoing{.to = bogdan, .message = OpponentForfeit{"Ana"}}});
	CHECK(hub.Leave(ana) == Messages{});
	CHECK(hub.PlayerCount() == 1);
}

TEST_CASE("Players may share a name", "[game-hub]")
{
	GameHub hub = MakeHub();
	const PlayerId first = hub.Join("Ana").player;
	const auto [second, messages] = hub.Join("Ana");
	CHECK(first != second);
	CHECK(messages == Messages{
		Outgoing{.to = second, .message = LoggedIn{}},
		Outgoing{.to = first, .message = GameAgainst({"Ana"})},
		Outgoing{.to = second, .message = GameAgainst({"Ana"})}});
}

TEST_CASE("Every question gets picked", "[game-hub]")
{
	GameHub hub = MakeHub(2, {
		{.text = "First?", .options = {"a", "b", "c", "d"}, .correctOption = 0},
		{.text = "Second?", .options = {"a", "b", "c", "d"}, .correctOption = 0},
		{.text = "Third?", .options = {"a", "b", "c", "d"}, .correctOption = 0},
	});
	std::set<std::string> seen;
	for (int player = 0; player < 200; ++player)
	{
		for (const Outgoing& outgoing : hub.Join("Ana").messages)
		{
			if (const auto* game = std::get_if<GameStarted>(&outgoing.message))
			{
				seen.insert(game->question);
			}
		}
	}
	CHECK(seen == std::set<std::string>{"First?", "Second?", "Third?"});
}

TEST_CASE("The largest game fits in a message", "[game-hub]")
{
	// Control characters take six bytes each in JSON, the worst case.
	const std::string option(Question::kMaxOptionBytes, '\x01');
	GameHub hub = MakeHub(Game::kMaxPlayers,
		{{.text = std::string(Question::kMaxTextBytes, '\x01'), .options = {option, option, option, option}, .correctOption = 0}});

	std::vector<Outgoing> messages;
	for (std::size_t player = 0; player < Game::kMaxPlayers; ++player)
	{
		messages = hub.Join(std::string(protocol::kMaxNameBytes, '\x01')).messages;
	}
	REQUIRE(messages.size() == Game::kMaxPlayers + 1);
	CHECK(protocol::ParseServerMessage(protocol::Serialize(messages.back().message)) == messages.back().message);
}

TEST_CASE("Nothing is left behind when everyone has gone", "[game-hub]")
{
	GameHub hub = MakeHub(3);
	std::mt19937 random(2016);
	std::vector<PlayerId> players;
	for (int round = 0; round < 20'000; ++round)
	{
		if (players.empty() || random() % 2 == 0)
		{
			players.push_back(hub.Join("Ana").player);
		}
		else
		{
			std::swap(players[random() % players.size()], players.back());
			std::ignore = hub.Leave(players.back());
			players.pop_back();
		}
		REQUIRE(hub.PlayerCount() == players.size());
	}
	for (const PlayerId player : players)
	{
		std::ignore = hub.Leave(player);
	}
	CHECK(hub.PlayerCount() == 0);
	CHECK(hub.GameCount() == 0);
}

TEST_CASE("Unusable questions and settings are refused", "[game-hub]")
{
	CHECK_THAT(GameHub::Create({}, {}).error(), ContainsSubstring("no questions"));
	CHECK_THAT(GameHub::Create({kQuestion, Question{.text = "Broken?", .options = {}, .correctOption = 0}}, {}).error(), ContainsSubstring("question 2"));
	CHECK_THAT(GameHub::Create({kQuestion}, {.playersPerGame = 1}).error(), ContainsSubstring("not 1"));
	CHECK_THAT(GameHub::Create({kQuestion}, {.playersPerGame = 11}).error(), ContainsSubstring("not 11"));
}
