#include "core/GameHub.h"

#include <gmock/gmock.h>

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
using protocol::OpponentLeft;
using testing::ElementsAre;
using testing::HasSubstr;
using testing::IsEmpty;

namespace
{
	const Question kQuestion{"What is 2 + 2?", {"3", "4", "5", "6"}, 1};

	GameHub MakeHub(std::size_t playersPerLobby = 2, std::vector<Question> questions = {kQuestion})
	{
		return GameHub::Create(std::move(questions), {.playersPerLobby = playersPerLobby, .seed = 2016}).value();
	}

	GameStarted Game(std::vector<std::string> opponents)
	{
		return {std::move(opponents), kQuestion.text, kQuestion.options};
	}
}

TEST(GameHub, TheFirstPlayerWaits)
{
	GameHub hub = MakeHub();
	const auto [ana, messages] = hub.Join("Ana");
	EXPECT_THAT(messages, ElementsAre(Outgoing{ana, LoggedIn{}}));
	EXPECT_EQ(hub.LobbyCount(), 0u);
}

TEST(GameHub, TheSecondPlayerStartsAGame)
{
	GameHub hub = MakeHub();
	const PlayerId ana = hub.Join("Ana").player;
	const auto [bogdan, messages] = hub.Join("Bogdan");
	EXPECT_THAT(messages, ElementsAre(
		Outgoing{bogdan, LoggedIn{}},
		Outgoing{ana, Game({"Bogdan"})},
		Outgoing{bogdan, Game({"Ana"})}));
	EXPECT_EQ(hub.LobbyCount(), 1u);
}

TEST(GameHub, OnlyTheAnsweringPlayerIsToldIfTheyAreRight)
{
	GameHub hub = MakeHub();
	const PlayerId ana = hub.Join("Ana").player;
	const PlayerId bogdan = hub.Join("Bogdan").player;
	EXPECT_THAT(hub.Answer(ana, 1), ElementsAre(Outgoing{ana, AnswerChecked{true}}));
	EXPECT_THAT(hub.Answer(bogdan, 0), ElementsAre(Outgoing{bogdan, AnswerChecked{false}}));
	EXPECT_THAT(hub.Answer(bogdan, 99), ElementsAre(Outgoing{bogdan, AnswerChecked{false}}));
}

TEST(GameHub, AnswersOutsideAGameAreRejected)
{
	GameHub hub = MakeHub();
	const PlayerId ana = hub.Join("Ana").player;
	EXPECT_THAT(hub.Answer(ana, 1), ElementsAre(Outgoing{ana, Error{ErrorCode::NotInGame}}));

	constexpr PlayerId stranger{999};
	EXPECT_THAT(hub.Answer(stranger, 1), ElementsAre(Outgoing{stranger, Error{ErrorCode::NotInGame}}));
}

TEST(GameHub, SupportsLargerLobbies)
{
	GameHub hub = MakeHub(3);
	const PlayerId ana = hub.Join("Ana").player;
	const PlayerId bogdan = hub.Join("Bogdan").player;
	EXPECT_EQ(hub.LobbyCount(), 0u);
	const auto [corina, messages] = hub.Join("Corina");
	EXPECT_THAT(messages, ElementsAre(
		Outgoing{corina, LoggedIn{}},
		Outgoing{ana, Game({"Bogdan", "Corina"})},
		Outgoing{bogdan, Game({"Ana", "Corina"})},
		Outgoing{corina, Game({"Ana", "Bogdan"})}));
}

// The old server left the other player waiting without a word.
TEST(GameHub, TheOthersAreToldWhenAPlayerLeaves)
{
	GameHub hub = MakeHub(3);
	const PlayerId ana = hub.Join("Ana").player;
	const PlayerId bogdan = hub.Join("Bogdan").player;
	const PlayerId corina = hub.Join("Corina").player;
	EXPECT_THAT(hub.Leave(bogdan), ElementsAre(
		Outgoing{ana, OpponentLeft{"Bogdan"}},
		Outgoing{corina, OpponentLeft{"Bogdan"}}));
	EXPECT_THAT(hub.Answer(ana, 1), ElementsAre(Outgoing{ana, AnswerChecked{true}}));
}

// The old server could pair a new player with one who was already gone.
TEST(GameHub, PlayersWhoLeftAreNotMatched)
{
	GameHub hub = MakeHub();
	EXPECT_THAT(hub.Leave(hub.Join("Ana").player), IsEmpty());
	const PlayerId bogdan = hub.Join("Bogdan").player;
	EXPECT_EQ(hub.LobbyCount(), 0u);
	const auto [corina, messages] = hub.Join("Corina");
	EXPECT_THAT(messages, ElementsAre(
		Outgoing{corina, LoggedIn{}},
		Outgoing{bogdan, Game({"Corina"})},
		Outgoing{corina, Game({"Bogdan"})}));
}

TEST(GameHub, LeavingTwiceDoesNothing)
{
	GameHub hub = MakeHub();
	const PlayerId ana = hub.Join("Ana").player;
	const PlayerId bogdan = hub.Join("Bogdan").player;
	EXPECT_THAT(hub.Leave(ana), ElementsAre(Outgoing{bogdan, OpponentLeft{"Ana"}}));
	EXPECT_THAT(hub.Leave(ana), IsEmpty());
	EXPECT_EQ(hub.PlayerCount(), 1u);
}

TEST(GameHub, PlayersMayShareAName)
{
	GameHub hub = MakeHub();
	const PlayerId first = hub.Join("Ana").player;
	const auto [second, messages] = hub.Join("Ana");
	EXPECT_NE(first, second);
	EXPECT_THAT(messages, ElementsAre(
		Outgoing{second, LoggedIn{}},
		Outgoing{first, Game({"Ana"})},
		Outgoing{second, Game({"Ana"})}));
}

TEST(GameHub, EveryQuestionGetsPicked)
{
	GameHub hub = MakeHub(2, {
		{"First?", {"a", "b", "c", "d"}, 0},
		{"Second?", {"a", "b", "c", "d"}, 0},
		{"Third?", {"a", "b", "c", "d"}, 0},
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
	EXPECT_THAT(seen, ElementsAre("First?", "Second?", "Third?"));
}

TEST(GameHub, TheLargestGameFitsInAMessage)
{
	// Control characters take six bytes each in JSON, the worst case.
	const std::string option(Question::kMaxOptionBytes, '\x01');
	GameHub hub = MakeHub(Lobby::kMaxPlayers,
		{{std::string(Question::kMaxTextBytes, '\x01'), {option, option, option, option}, 0}});

	std::vector<Outgoing> messages;
	for (std::size_t player = 0; player < Lobby::kMaxPlayers; ++player)
	{
		messages = hub.Join(std::string(protocol::kMaxNameBytes, '\x01')).messages;
	}
	ASSERT_EQ(messages.size(), Lobby::kMaxPlayers + 1);
	EXPECT_EQ(protocol::ParseServerMessage(protocol::Serialize(messages.back().message)), messages.back().message);
}

TEST(GameHub, NothingIsLeftBehindWhenEveryoneHasGone)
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
		ASSERT_EQ(hub.PlayerCount(), players.size());
	}
	for (const PlayerId player : players)
	{
		std::ignore = hub.Leave(player);
	}
	EXPECT_EQ(hub.PlayerCount(), 0u);
	EXPECT_EQ(hub.LobbyCount(), 0u);
}

TEST(GameHub, UnusableQuestionsAndSettingsAreRefused)
{
	EXPECT_THAT(GameHub::Create({}, {}).error(), HasSubstr("no questions"));
	EXPECT_THAT(GameHub::Create({kQuestion, Question{"Broken?", {}, 0}}, {}).error(), HasSubstr("question 2"));
	EXPECT_THAT(GameHub::Create({kQuestion}, {.playersPerLobby = 1}).error(), HasSubstr("not 1"));
	EXPECT_THAT(GameHub::Create({kQuestion}, {.playersPerLobby = 11}).error(), HasSubstr("not 11"));
}
