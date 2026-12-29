#pragma once

#include <cstdint>

namespace quiz
{
	// Separate types, so one can't be passed as the other by mistake.
	enum class PlayerId : std::uint64_t {};
	enum class LobbyId : std::uint64_t {};
}
