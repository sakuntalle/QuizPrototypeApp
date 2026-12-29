#pragma once

#include "protocol/Messages.h"

#include <array>
#include <cstddef>
#include <string>

namespace quiz
{
	struct Question
	{
		// Low enough for any question to fit in one message.
		static constexpr std::size_t kMaxTextBytes = 1000;
		static constexpr std::size_t kMaxOptionBytes = 200;

		std::string text;
		std::array<std::string, protocol::kOptionCount> options;
		std::size_t correctOption = 0;

		[[nodiscard]] bool IsValid() const;
	};
}
