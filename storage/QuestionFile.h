#pragma once

#include "core/Question.h"

#include <expected>
#include <istream>
#include <string>
#include <vector>

namespace quiz
{
	// Reads questions from text with one question per line:
	//
	//   question,answer 1,answer 2,answer 3,answer 4,index of the correct one (0-3)
	//
	// Blank lines are skipped. On an error, returns a message with the line number.
	[[nodiscard]] std::expected<std::vector<Question>, std::string> ReadQuestions(std::istream& input);
}
