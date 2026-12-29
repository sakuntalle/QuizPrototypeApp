#pragma once

#include "core/Question.h"

#include <expected>
#include <span>
#include <string>
#include <vector>

namespace quiz
{
	// Errors are messages for the person who runs the server.
	class QuestionStore
	{
	public:
		virtual ~QuestionStore() = default;

		[[nodiscard]] virtual std::expected<std::vector<Question>, std::string> Load() = 0;

		// Adds all of the questions, or none if one of them can't be added.
		[[nodiscard]] virtual std::expected<void, std::string> Add(std::span<const Question> questions) = 0;
	};
}
