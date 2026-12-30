#pragma once

#include "core/Game.h"
#include "core/Ids.h"
#include "core/Matchmaker.h"
#include "core/Question.h"
#include "protocol/Messages.h"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

namespace quiz
{
	struct Outgoing
	{
		PlayerId to;
		protocol::ServerMessage message;

		[[nodiscard]] bool operator==(const Outgoing&) const = default;
	};

	// Keeps track of all the players and all the running games. The server has one
	// GameHub, which has:
	//
	//   one Matchmaker   the players who are waiting for a game
	//   many Games       the ones that are running
	//
	// A new player waits in the Matchmaker. Once enough are waiting, they get a
	// Game with one question, and stay in it until they disconnect.
	//
	// It does no networking: each call returns the messages to send. Not safe to
	// use from several threads.
	class GameHub
	{
	public:
		struct Settings
		{
			std::size_t playersPerGame = Game::kMinPlayers;
			// The same seed picks the same questions, which tests rely on.
			std::uint64_t seed = std::random_device{}();
		};

		struct JoinResult
		{
			PlayerId player;
			std::vector<Outgoing> messages;
		};

		// Fails, with the reason, if the questions or settings can't be used.
		[[nodiscard]] static std::expected<GameHub, std::string> Create(std::vector<Question> questions, Settings settings);

		// Adds a player, and starts a game if enough players are waiting.
		[[nodiscard]] JoinResult Join(std::string name);

		[[nodiscard]] std::vector<Outgoing> Answer(PlayerId player, std::size_t option);

		// Call this when a player disconnects.
		[[nodiscard]] std::vector<Outgoing> Leave(PlayerId player);

		[[nodiscard]] std::size_t PlayerCount() const { return m_players.size(); }
		[[nodiscard]] std::size_t GameCount() const { return m_games.size(); }

	private:
		struct Player
		{
			std::string name;
			std::optional<GameId> game;
		};

		GameHub(std::vector<std::shared_ptr<const Question>> questions, const Settings& settings);

		void StartGame(std::vector<PlayerId> players, std::vector<Outgoing>& messages);
		[[nodiscard]] std::shared_ptr<const Question> PickQuestion();

		// Shared with the games, so that they can finish with their question even
		// after it is removed from here.
		std::vector<std::shared_ptr<const Question>> m_questions;
		std::mt19937_64 m_random;
		Matchmaker m_matchmaker;
		std::unordered_map<PlayerId, Player> m_players;
		std::unordered_map<GameId, Game> m_games;
		std::uint64_t m_nextPlayer = 1;
		std::uint64_t m_nextGame = 1;
	};
}
