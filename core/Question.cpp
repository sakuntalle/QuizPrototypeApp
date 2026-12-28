#include "core/Question.h"

#include <algorithm>

namespace quiz
{
	bool Question::IsValid() const
	{
		const auto fits = [](const std::string& value, std::size_t maxBytes)
		{
			return !value.empty() && value.size() <= maxBytes;
		};
		return fits(text, kMaxTextBytes)
			&& std::ranges::all_of(options, [&](const std::string& option) { return fits(option, kMaxOptionBytes); })
			&& correctOption < options.size();
	}
}
