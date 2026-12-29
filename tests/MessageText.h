#pragma once

#include "protocol/Keys.h"

#include <format>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>

// Writes messages by hand, also those that Serialize() would never write.

// The values are JSON too: Quoted("Ana"), "7", "[]".
using JsonFields = std::initializer_list<std::pair<std::string_view, std::string>>;

[[nodiscard]] inline std::string Quoted(std::string_view text)
{
	return std::format("\"{}\"", text);
}

[[nodiscard]] inline std::string JsonText(JsonFields fields)
{
	std::string text;
	for (const auto& [key, value] : fields)
	{
		text += std::format("{}{}:{}", text.empty() ? "" : ",", Quoted(key), value);
	}
	return "{" + text + "}";
}

// The type comes first, as in the messages that Serialize() writes.
[[nodiscard]] inline std::string MessageText(std::string_view type, JsonFields fields = {})
{
	const std::string start = JsonText({{quiz::protocol::keys::kType, Quoted(type)}});
	const std::string rest = JsonText(fields);
	return fields.size() == 0 ? start : start.substr(0, start.size() - 1) + "," + rest.substr(1);
}
