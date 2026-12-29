#include "core/Matchmaker.h"

namespace quiz
{
	Matchmaker::Matchmaker(std::size_t groupSize)
		: m_groupSize(groupSize)
	{
	}

	std::optional<std::vector<PlayerId>> Matchmaker::Add(PlayerId player)
	{
		if (m_positions.contains(player))
		{
			return std::nullopt;
		}
		m_positions.emplace(player, m_queue.insert(m_queue.end(), player));
		if (m_queue.size() < m_groupSize)
		{
			return std::nullopt;
		}

		std::vector<PlayerId> group(m_queue.begin(), m_queue.end());
		m_queue.clear();
		m_positions.clear();
		return group;
	}

	void Matchmaker::Remove(PlayerId player)
	{
		if (const auto position = m_positions.find(player); position != m_positions.end())
		{
			m_queue.erase(position->second);
			m_positions.erase(position);
		}
	}
}
