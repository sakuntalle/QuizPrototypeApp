#pragma once

#include "core/Ids.h"
#include "core/Lobby.h"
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

	// The players and games of one server thread. It does no networking: each
	// call returns the messages to send. Not safe to use from several threads.
	class GameHub
	{
	public:
		struct Settings
		{
			std::size_t playersPerLobby = Lobby::kMinPlayers;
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
		[[nodiscard]] std::size_t LobbyCount() const { return m_lobbies.size(); }

	private:
		struct Player
		{
			std::string name;
			std::optional<LobbyId> lobby;
		};

		GameHub(std::vector<std::shared_ptr<const Question>> questions, const Settings& settings);

		void StartGame(std::vector<PlayerId> players, std::vector<Outgoing>& messages);
		[[nodiscard]] std::shared_ptr<const Question> PickQuestion();

		std::vector<std::shared_ptr<const Question>> m_questions;
		std::mt19937_64 m_random;
		Matchmaker m_matchmaker;
		std::unordered_map<PlayerId, Player> m_players;
		std::unordered_map<LobbyId, Lobby> m_lobbies;
		std::uint64_t m_nextPlayer = 1;
		std::uint64_t m_nextLobby = 1;
	};
}
