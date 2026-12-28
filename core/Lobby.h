#pragma once

#include "core/Ids.h"
#include "core/Question.h"

#include <cstddef>
#include <memory>
#include <span>
#include <vector>

namespace quiz
{
	// One running game: its players and their question.
	class Lobby
	{
	public:
		static constexpr std::size_t kMinPlayers = 2;
		static constexpr std::size_t kMaxPlayers = 10;

		Lobby(std::vector<PlayerId> players, std::shared_ptr<const Question> question);

		[[nodiscard]] std::span<const PlayerId> Players() const { return m_players; }
		[[nodiscard]] const Question& CurrentQuestion() const { return *m_question; }
		[[nodiscard]] bool IsCorrect(std::size_t option) const { return option == m_question->correctOption; }

		void Remove(PlayerId player);

	private:
		std::vector<PlayerId> m_players;
		// Shared, because many lobbies play the same question.
		std::shared_ptr<const Question> m_question;
	};
}
