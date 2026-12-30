#include "core/Game.h"

#include <utility>

namespace quiz
{
	Game::Game(std::vector<PlayerId> players, std::shared_ptr<const Question> question)
		: m_players(std::move(players))
		, m_question(std::move(question))
	{
	}

	void Game::Remove(PlayerId player)
	{
		std::erase(m_players, player);
	}
}
