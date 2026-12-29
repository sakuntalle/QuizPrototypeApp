#include "core/Lobby.h"

#include <utility>

namespace quiz
{
	Lobby::Lobby(std::vector<PlayerId> players, std::shared_ptr<const Question> question)
		: m_players(std::move(players))
		, m_question(std::move(question))
	{
	}

	void Lobby::Remove(PlayerId player)
	{
		std::erase(m_players, player);
	}
}
