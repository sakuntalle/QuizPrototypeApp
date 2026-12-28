#pragma once

#include "core/Ids.h"

#include <cstddef>
#include <list>
#include <optional>
#include <unordered_map>
#include <vector>

namespace quiz
{
	// Groups waiting players, first come, first served. Adding and removing a
	// player takes the same time however many are waiting.
	class Matchmaker
	{
	public:
		explicit Matchmaker(std::size_t groupSize);

		// Returns a full group, which stops waiting, once there is one.
		// Adding a player who already waits changes nothing.
		[[nodiscard]] std::optional<std::vector<PlayerId>> Add(PlayerId player);

		void Remove(PlayerId player);

		[[nodiscard]] std::size_t WaitingCount() const { return m_queue.size(); }

	private:
		std::size_t m_groupSize;
		std::list<PlayerId> m_queue;
		std::unordered_map<PlayerId, std::list<PlayerId>::iterator> m_positions;
	};
}
