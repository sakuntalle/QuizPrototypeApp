#include "core/GameHub.h"

#include <format>
#include <utility>

namespace quiz
{
	std::expected<GameHub, std::string> GameHub::Create(std::vector<Question> questions, Settings settings)
	{
		if (settings.playersPerLobby < Lobby::kMinPlayers || settings.playersPerLobby > Lobby::kMaxPlayers)
		{
			return std::unexpected(std::format("a lobby needs {} to {} players, not {}",
				Lobby::kMinPlayers, Lobby::kMaxPlayers, settings.playersPerLobby));
		}
		if (questions.empty())
		{
			return std::unexpected("there are no questions");
		}

		std::vector<std::shared_ptr<const Question>> shared;
		shared.reserve(questions.size());
		for (Question& question : questions)
		{
			if (!question.IsValid())
			{
				return std::unexpected(std::format("question {} is not valid: \"{}\"", shared.size() + 1, question.text));
			}
			shared.push_back(std::make_shared<const Question>(std::move(question)));
		}
		return GameHub(std::move(shared), settings);
	}

	GameHub::GameHub(std::vector<std::shared_ptr<const Question>> questions, const Settings& settings)
		: m_questions(std::move(questions))
		, m_random(settings.seed)
		, m_matchmaker(settings.playersPerLobby)
	{
	}

	GameHub::JoinResult GameHub::Join(std::string name)
	{
		const PlayerId player{m_nextPlayer++};
		m_players.emplace(player, Player{.name = std::move(name), .lobby = std::nullopt});

		JoinResult result{.player = player, .messages = {{.to = player, .message = protocol::LoggedIn{}}}};
		if (std::optional<std::vector<PlayerId>> group = m_matchmaker.Add(player))
		{
			StartGame(std::move(*group), result.messages);
		}
		return result;
	}

	std::vector<Outgoing> GameHub::Answer(PlayerId player, std::size_t option)
	{
		const auto found = m_players.find(player);
		if (found == m_players.end() || !found->second.lobby)
		{
			return {{.to = player, .message = protocol::Error{.code = protocol::ErrorCode::NotInGame}}};
		}
		const Lobby& lobby = m_lobbies.at(*found->second.lobby);
		return {{.to = player, .message = protocol::AnswerChecked{.correct = lobby.IsCorrect(option)}}};
	}

	std::vector<Outgoing> GameHub::Leave(PlayerId player)
	{
		// Take the player out first, so nothing below can find them.
		const auto left = m_players.extract(player);
		if (!left)
		{
			return {};
		}
		m_matchmaker.Remove(player);

		std::vector<Outgoing> messages;
		if (const std::optional<LobbyId> lobbyId = left.mapped().lobby)
		{
			Lobby& lobby = m_lobbies.at(*lobbyId);
			lobby.Remove(player);
			for (const PlayerId other : lobby.Players())
			{
				messages.push_back({.to = other, .message = protocol::OpponentForfeit{.name = left.mapped().name}});
			}
			if (lobby.Players().empty())
			{
				m_lobbies.erase(*lobbyId);
			}
		}
		return messages;
	}

	void GameHub::StartGame(std::vector<PlayerId> players, std::vector<Outgoing>& messages)
	{
		const LobbyId lobbyId{m_nextLobby++};
		const Lobby& lobby = m_lobbies.try_emplace(lobbyId, std::move(players), PickQuestion()).first->second;

		for (const PlayerId player : lobby.Players())
		{
			m_players.at(player).lobby = lobbyId;

			protocol::GameStarted game{
				.opponents = {},
				.question = lobby.CurrentQuestion().text,
				.options = lobby.CurrentQuestion().options,
			};
			for (const PlayerId other : lobby.Players())
			{
				if (other != player)
				{
					game.opponents.push_back(m_players.at(other).name);
				}
			}
			messages.push_back({.to = player, .message = std::move(game)});
		}
	}

	std::shared_ptr<const Question> GameHub::PickQuestion()
	{
		std::uniform_int_distribution<std::size_t> index(0, m_questions.size() - 1);
		return m_questions[index(m_random)];
	}
}
