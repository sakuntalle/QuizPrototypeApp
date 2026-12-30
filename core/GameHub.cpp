#include "core/GameHub.h"

#include <format>
#include <utility>

namespace quiz
{
	std::expected<GameHub, std::string> GameHub::Create(std::vector<Question> questions, Settings settings)
	{
		if (settings.playersPerGame < Game::kMinPlayers || settings.playersPerGame > Game::kMaxPlayers)
		{
			return std::unexpected(std::format("a game needs {} to {} players, not {}",
				Game::kMinPlayers, Game::kMaxPlayers, settings.playersPerGame));
		}
		if (questions.empty())
		{
			return std::unexpected("there are no questions");
		}

		std::vector<std::shared_ptr<const Question>> checkedQuestions;
		checkedQuestions.reserve(questions.size());
		for (Question& question : questions)
		{
			if (!question.IsValid())
			{
				return std::unexpected(std::format("question {} is not valid: \"{}\"", checkedQuestions.size() + 1, question.text));
			}
			checkedQuestions.push_back(std::make_shared<const Question>(std::move(question)));
		}
		return GameHub(std::move(checkedQuestions), settings);
	}

	GameHub::GameHub(std::vector<std::shared_ptr<const Question>> questions, const Settings& settings)
		: m_questions(std::move(questions))
		, m_random(settings.seed)
		, m_matchmaker(settings.playersPerGame)
	{
	}

	GameHub::JoinResult GameHub::Join(std::string name)
	{
		const PlayerId player{m_nextPlayer++};
		m_players.emplace(player, Player{.name = std::move(name), .game = std::nullopt});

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
		if (found == m_players.end() || !found->second.game)
		{
			return {{.to = player, .message = protocol::Error{.code = protocol::ErrorCode::NotInGame}}};
		}
		const Game& game = m_games.at(*found->second.game);
		return {{.to = player, .message = protocol::AnswerChecked{.correct = game.IsCorrect(option)}}};
	}

	std::vector<Outgoing> GameHub::Leave(PlayerId leftPlayerId)
	{
		// Take the player out first, so nothing below can find them.
		const auto leftPlayer = m_players.extract(leftPlayerId);
		if (!leftPlayer)
		{
			return {};
		}
		m_matchmaker.Remove(leftPlayerId);

		std::vector<Outgoing> messages;
		if (const std::optional<GameId> gameId = leftPlayer.mapped().game)
		{
			Game& game = m_games.at(*gameId);
			game.Remove(leftPlayerId);
			for (const PlayerId other : game.Players())
			{
				messages.push_back({.to = other, .message = protocol::OpponentForfeit{.name = leftPlayer.mapped().name}});
			}
			if (game.Players().empty())
			{
				m_games.erase(*gameId);
			}
		}
		return messages;
	}

	void GameHub::StartGame(std::vector<PlayerId> players, std::vector<Outgoing>& messages)
	{
		const GameId gameId{m_nextGame++};
		const Game& game = m_games.try_emplace(gameId, std::move(players), PickQuestion()).first->second;

		for (const PlayerId player : game.Players())
		{
			m_players.at(player).game = gameId;

			protocol::GameStarted started{
				.opponents = {},
				.question = game.CurrentQuestion().text,
				.options = game.CurrentQuestion().options,
			};
			for (const PlayerId other : game.Players())
			{
				if (other != player)
				{
					started.opponents.push_back(m_players.at(other).name);
				}
			}
			messages.push_back({.to = player, .message = std::move(started)});
		}
	}

	std::shared_ptr<const Question> GameHub::PickQuestion()
	{
		std::uniform_int_distribution<std::size_t> index(0, m_questions.size() - 1);
		return m_questions[index(m_random)];
	}
}
