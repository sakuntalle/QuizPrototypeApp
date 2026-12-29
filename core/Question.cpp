#include "core/Question.h"

#include <algorithm>

namespace quiz
{
	namespace
	{
		// Clients would reject text that is not UTF-8, and lose their connection.
		[[nodiscard]] bool SurvivesTheTrip(const Question& question)
		{
			const protocol::ServerMessage message = protocol::GameStarted{
				.opponents = {},
				.question = question.text,
				.options = question.options,
			};
			return protocol::ParseServerMessage(protocol::Serialize(message)) == message;
		}
	}

	bool Question::IsValid() const
	{
		const auto fits = [](const std::string& value, std::size_t maxBytes)
		{
			return !value.empty() && value.size() <= maxBytes;
		};
		return fits(text, kMaxTextBytes)
			&& std::ranges::all_of(options, [&](const std::string& option) { return fits(option, kMaxOptionBytes); })
			&& correctOption < options.size()
			&& SurvivesTheTrip(*this);
	}
}
