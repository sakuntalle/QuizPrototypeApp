#include "protocol/Messages.h"

#include <boost/json.hpp>

#include <algorithm>
#include <cstdint>
#include <optional>
#include <utility>

namespace json = boost::json;

namespace quiz::protocol
{
	namespace
	{
		constexpr std::size_t kMaxNesting = 4;

		constexpr std::array<std::pair<ErrorCode, std::string_view>, 4> kErrorNames{{
			{ErrorCode::BadMessage, "bad_message"},
			{ErrorCode::UnsupportedVersion, "unsupported_version"},
			{ErrorCode::BadName, "bad_name"},
			{ErrorCode::NotInGame, "not_in_game"},
		}};

		template <typename... Handlers>
		struct Overloaded : Handlers...
		{
			using Handlers::operator()...;
		};

		std::string_view ErrorName(ErrorCode code)
		{
			const auto found = std::ranges::find(kErrorNames, code, &std::pair<ErrorCode, std::string_view>::first);
			return found != kErrorNames.end() ? found->second : kErrorNames.front().second;
		}

		std::optional<json::object> ParseObject(std::string_view text, std::size_t maxBytes)
		{
			if (text.size() > maxBytes)
			{
				return std::nullopt;
			}
			json::parse_options options;
			options.max_depth = kMaxNesting;
			boost::system::error_code error;
			json::value value = json::parse(text, error, {}, options);
			if (error || !value.is_object())
			{
				return std::nullopt;
			}
			return std::move(value.as_object());
		}

		std::optional<std::string> ToString(const json::value& value)
		{
			const json::string* text = value.if_string();
			return text ? std::optional(std::string(text->data(), text->size())) : std::nullopt;
		}

		std::optional<std::string> GetString(const json::object& object, std::string_view key)
		{
			const json::value* value = object.if_contains(key);
			return value ? ToString(*value) : std::nullopt;
		}

		std::optional<std::int64_t> GetInteger(const json::object& object, std::string_view key)
		{
			const json::value* value = object.if_contains(key);
			const std::int64_t* number = value ? value->if_int64() : nullptr;
			return number ? std::optional(*number) : std::nullopt;
		}

		std::optional<bool> GetBool(const json::object& object, std::string_view key)
		{
			const json::value* value = object.if_contains(key);
			const bool* flag = value ? value->if_bool() : nullptr;
			return flag ? std::optional(*flag) : std::nullopt;
		}

		std::optional<std::vector<std::string>> GetStrings(const json::object& object, std::string_view key)
		{
			const json::value* value = object.if_contains(key);
			const json::array* array = value ? value->if_array() : nullptr;
			if (!array)
			{
				return std::nullopt;
			}
			std::vector<std::string> strings;
			strings.reserve(array->size());
			for (const json::value& item : *array)
			{
				std::optional<std::string> text = ToString(item);
				if (!text)
				{
					return std::nullopt;
				}
				strings.push_back(std::move(*text));
			}
			return strings;
		}

		template <typename Strings>
		json::array ToArray(const Strings& strings)
		{
			json::array array;
			array.reserve(strings.size());
			for (const std::string& text : strings)
			{
				array.emplace_back(text);
			}
			return array;
		}

		std::expected<ClientMessage, ErrorCode> ParseLogin(const json::object& object)
		{
			// Checked first: the rest may look different in another version.
			if (GetInteger(object, "version") != kVersion)
			{
				return std::unexpected(ErrorCode::UnsupportedVersion);
			}
			std::optional<std::string> name = GetString(object, "name");
			if (!name || name->empty() || name->size() > kMaxNameBytes)
			{
				return std::unexpected(ErrorCode::BadName);
			}
			return Login{std::move(*name)};
		}

		std::expected<ServerMessage, ErrorCode> ParseGameStarted(const json::object& object)
		{
			std::optional<std::vector<std::string>> opponents = GetStrings(object, "opponents");
			std::optional<std::string> question = GetString(object, "question");
			std::optional<std::vector<std::string>> options = GetStrings(object, "options");
			if (!opponents || !question || !options || options->size() != kOptionCount)
			{
				return std::unexpected(ErrorCode::BadMessage);
			}
			GameStarted message{std::move(*opponents), std::move(*question), {}};
			std::ranges::move(*options, message.options.begin());
			return message;
		}

		std::expected<ServerMessage, ErrorCode> ParseError(const json::object& object)
		{
			const std::optional<std::string> name = GetString(object, "code");
			if (!name)
			{
				return std::unexpected(ErrorCode::BadMessage);
			}
			const auto found = std::ranges::find(kErrorNames, std::string_view(*name), &std::pair<ErrorCode, std::string_view>::second);
			if (found == kErrorNames.end())
			{
				return std::unexpected(ErrorCode::BadMessage);
			}
			return Error{found->first};
		}
	}

	std::string Serialize(const ClientMessage& message)
	{
		return json::serialize(std::visit(Overloaded{
			[](const Login& login)
			{
				return json::object{{"type", "login"}, {"version", kVersion}, {"name", login.name}};
			},
			[](const Answer& answer)
			{
				return json::object{{"type", "answer"}, {"option", answer.option}};
			},
		}, message));
	}

	std::string Serialize(const ServerMessage& message)
	{
		return json::serialize(std::visit(Overloaded{
			[](const LoggedIn&)
			{
				return json::object{{"type", "logged_in"}};
			},
			[](const GameStarted& game)
			{
				return json::object{
					{"type", "game_started"},
					{"opponents", ToArray(game.opponents)},
					{"question", game.question},
					{"options", ToArray(game.options)},
				};
			},
			[](const AnswerChecked& answer)
			{
				return json::object{{"type", "answer_checked"}, {"correct", answer.correct}};
			},
			[](const OpponentLeft& opponent)
			{
				return json::object{{"type", "opponent_left"}, {"name", opponent.name}};
			},
			[](const KeepAlive& keepAlive)
			{
				return json::object{{"type", "keep_alive"}, {"next_ms", keepAlive.next.count()}};
			},
			[](const Error& error)
			{
				return json::object{{"type", "error"}, {"code", ErrorName(error.code)}};
			},
		}, message));
	}

	std::expected<ClientMessage, ErrorCode> ParseClientMessage(std::string_view text)
	{
		const std::optional<json::object> object = ParseObject(text, kMaxClientMessageBytes);
		if (!object)
		{
			return std::unexpected(ErrorCode::BadMessage);
		}
		const std::optional<std::string> type = GetString(*object, "type");
		if (type == "login")
		{
			return ParseLogin(*object);
		}
		if (type == "answer")
		{
			const std::optional<std::int64_t> option = GetInteger(*object, "option");
			if (option && *option >= 0 && std::cmp_less(*option, kOptionCount))
			{
				return Answer{static_cast<std::size_t>(*option)};
			}
		}
		return std::unexpected(ErrorCode::BadMessage);
	}

	std::expected<ServerMessage, ErrorCode> ParseServerMessage(std::string_view text)
	{
		const std::optional<json::object> object = ParseObject(text, kMaxServerMessageBytes);
		if (!object)
		{
			return std::unexpected(ErrorCode::BadMessage);
		}
		const std::optional<std::string> type = GetString(*object, "type");
		if (type == "logged_in")
		{
			return LoggedIn{};
		}
		if (type == "game_started")
		{
			return ParseGameStarted(*object);
		}
		if (type == "answer_checked")
		{
			if (const std::optional<bool> correct = GetBool(*object, "correct"))
			{
				return AnswerChecked{*correct};
			}
		}
		if (type == "opponent_left")
		{
			if (std::optional<std::string> name = GetString(*object, "name"))
			{
				return OpponentLeft{std::move(*name)};
			}
		}
		if (type == "keep_alive")
		{
			const std::optional<std::int64_t> next = GetInteger(*object, "next_ms");
			if (next && *next > 0 && *next <= kMaxKeepAlive.count())
			{
				return KeepAlive{std::chrono::milliseconds(*next)};
			}
		}
		if (type == "error")
		{
			return ParseError(*object);
		}
		return std::unexpected(ErrorCode::BadMessage);
	}
}
