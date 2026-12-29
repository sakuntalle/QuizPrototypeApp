#pragma once

#include <string_view>

// The names of the fields in the JSON text of the messages. This is the only
// place that spells them out, and the tests use them too. The names of the
// messages are their kType in Messages.h.
namespace quiz::protocol::keys
{
	inline constexpr std::string_view kType = "type";
	inline constexpr std::string_view kVersion = "version";
	inline constexpr std::string_view kName = "name";
	inline constexpr std::string_view kOption = "option";
	inline constexpr std::string_view kOpponents = "opponents";
	inline constexpr std::string_view kQuestion = "question";
	inline constexpr std::string_view kOptions = "options";
	inline constexpr std::string_view kCorrect = "correct";
	inline constexpr std::string_view kNextMs = "next_ms";
	inline constexpr std::string_view kCode = "code";
}
