#include "protocol/Messages.h"

#include "protocol/Keys.h"
#include "protocol/StringRange.h"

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
			{ErrorCode::InvalidMessage, "invalid_message"},
			{ErrorCode::UnsupportedVersion, "unsupported_version"},
			{ErrorCode::BadName, "bad_name"},
			{ErrorCode::NotInGame, "not_in_game"},
		}};

		// Makes one function object out of several lambdas, one for each type of
		// message, for std::visit.
		template <typename... Handlers>
		struct Overloaded : Handlers...
		{
			using Handlers::operator()...;
		};

		[[nodiscard]] std::optional<json::object> ParseObject(std::string_view text, std::size_t maxBytes)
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

		[[nodiscard]] std::optional<std::string> ToString(const json::value& value)
		{
			const json::string* text = value.if_string();
			return text ? std::optional(std::string(text->data(), text->size())) : std::nullopt;
		}

		[[nodiscard]] std::optional<std::string> GetString(const json::object& object, std::string_view key)
		{
			const json::value* value = object.if_contains(key);
			return value ? ToString(*value) : std::nullopt;
		}

		[[nodiscard]] std::optional<std::int64_t> GetInteger(const json::object& object, std::string_view key)
		{
			const json::value* value = object.if_contains(key);
			const std::int64_t* number = value ? value->if_int64() : nullptr;
			return number ? std::optional(*number) : std::nullopt;
		}

		[[nodiscard]] std::optional<bool> GetBool(const json::object& object, std::string_view key)
		{
			const json::value* value = object.if_contains(key);
			const bool* flag = value ? value->if_bool() : nullptr;
			return flag ? std::optional(*flag) : std::nullopt;
		}

		[[nodiscard]] std::optional<std::vector<std::string>> GetStrings(const json::object& object, std::string_view key)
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

		[[nodiscard]] json::array ToArray(const StringRange auto& strings)
		{
			json::array array;
			array.reserve(std::ranges::size(strings));
			for (const std::string& text : strings)
			{
				array.emplace_back(text);
			}
			return array;
		}

		[[nodiscard]] std::expected<ClientMessage, ErrorCode> ParseLogin(const json::object& object)
		{
			// Checked first: the rest may look different in another version.
			if (GetInteger(object, keys::kVersion) != kVersion)
			{
				return std::unexpected(ErrorCode::UnsupportedVersion);
			}
			std::optional<std::string> name = GetString(object, keys::kName);
			if (!name || name->empty() || name->size() > kMaxNameBytes)
			{
				return std::unexpected(ErrorCode::BadName);
			}
			return Login{.name = std::move(*name)};
		}

		[[nodiscard]] std::expected<ClientMessage, ErrorCode> ParseAnswer(const json::object& object)
		{
			const std::optional<std::int64_t> option = GetInteger(object, keys::kOption);
			if (!option || *option < 0 || std::cmp_greater_equal(*option, kOptionCount))
			{
				return std::unexpected(ErrorCode::InvalidMessage);
			}
			return Answer{.option = static_cast<std::size_t>(*option)};
		}

		[[nodiscard]] std::expected<ServerMessage, ErrorCode> ParseLoggedIn(const json::object&)
		{
			return LoggedIn{};
		}

		[[nodiscard]] std::expected<ServerMessage, ErrorCode> ParseGameStarted(const json::object& object)
		{
			std::optional<std::vector<std::string>> opponents = GetStrings(object, keys::kOpponents);
			std::optional<std::string> question = GetString(object, keys::kQuestion);
			std::optional<std::vector<std::string>> options = GetStrings(object, keys::kOptions);
			if (!opponents || !question || !options || options->size() != kOptionCount)
			{
				return std::unexpected(ErrorCode::InvalidMessage);
			}
			GameStarted message{.opponents = std::move(*opponents), .question = std::move(*question), .options = {}};
			std::ranges::move(*options, message.options.begin());
			return message;
		}

		[[nodiscard]] std::expected<ServerMessage, ErrorCode> ParseAnswerChecked(const json::object& object)
		{
			const std::optional<bool> correct = GetBool(object, keys::kCorrect);
			if (!correct)
			{
				return std::unexpected(ErrorCode::InvalidMessage);
			}
			return AnswerChecked{.correct = *correct};
		}

		[[nodiscard]] std::expected<ServerMessage, ErrorCode> ParseOpponentForfeit(const json::object& object)
		{
			std::optional<std::string> name = GetString(object, keys::kName);
			if (!name)
			{
				return std::unexpected(ErrorCode::InvalidMessage);
			}
			return OpponentForfeit{.name = std::move(*name)};
		}

		[[nodiscard]] std::expected<ServerMessage, ErrorCode> ParseKeepAlive(const json::object& object)
		{
			const std::optional<std::int64_t> next = GetInteger(object, keys::kNextMs);
			if (!next || *next <= 0 || *next > kMaxKeepAlive.count())
			{
				return std::unexpected(ErrorCode::InvalidMessage);
			}
			return KeepAlive{.next = std::chrono::milliseconds(*next)};
		}

		[[nodiscard]] std::expected<ServerMessage, ErrorCode> ParseError(const json::object& object)
		{
			const std::optional<std::string> name = GetString(object, keys::kCode);
			if (!name)
			{
				return std::unexpected(ErrorCode::InvalidMessage);
			}
			const auto found = std::ranges::find(kErrorNames, std::string_view(*name), &std::pair<ErrorCode, std::string_view>::second);
			if (found == kErrorNames.end())
			{
				return std::unexpected(ErrorCode::InvalidMessage);
			}
			return Error{.code = found->first};
		}

		// Which function reads the messages of a type.
		template <typename Message>
		struct Parser
		{
			std::string_view type;
			std::expected<Message, ErrorCode> (*parse)(const json::object& object);
		};

		constexpr std::array kClientParsers{
			Parser<ClientMessage>{.type = Login::kType, .parse = ParseLogin},
			Parser<ClientMessage>{.type = Answer::kType, .parse = ParseAnswer},
		};
		static_assert(kClientParsers.size() == std::variant_size_v<ClientMessage>);

		constexpr std::array kServerParsers{
			Parser<ServerMessage>{.type = LoggedIn::kType, .parse = ParseLoggedIn},
			Parser<ServerMessage>{.type = GameStarted::kType, .parse = ParseGameStarted},
			Parser<ServerMessage>{.type = AnswerChecked::kType, .parse = ParseAnswerChecked},
			Parser<ServerMessage>{.type = OpponentForfeit::kType, .parse = ParseOpponentForfeit},
			Parser<ServerMessage>{.type = KeepAlive::kType, .parse = ParseKeepAlive},
			Parser<ServerMessage>{.type = Error::kType, .parse = ParseError},
		};
		static_assert(kServerParsers.size() == std::variant_size_v<ServerMessage>);

		template <typename Message, std::size_t Count>
		[[nodiscard]] std::expected<Message, ErrorCode> Parse(
			std::string_view text, std::size_t maxBytes, const std::array<Parser<Message>, Count>& parsers)
		{
			const std::optional<json::object> object = ParseObject(text, maxBytes);
			if (!object)
			{
				return std::unexpected(ErrorCode::InvalidMessage);
			}
			const std::optional<std::string> type = GetString(*object, keys::kType);
			const auto parser = std::ranges::find_if(parsers, [&](const Parser<Message>& known) { return known.type == type; });
			if (parser == parsers.end())
			{
				return std::unexpected(ErrorCode::InvalidMessage);
			}
			return parser->parse(*object);
		}
	}

	std::string_view ErrorName(ErrorCode code)
	{
		const auto found = std::ranges::find(kErrorNames, code, &std::pair<ErrorCode, std::string_view>::first);
		return found != kErrorNames.end() ? found->second : kErrorNames.front().second;
	}

	std::string Serialize(const ClientMessage& message)
	{
		return json::serialize(std::visit(Overloaded{
			[](const Login& login)
			{
				return json::object{{keys::kType, Login::kType}, {keys::kVersion, kVersion}, {keys::kName, login.name}};
			},
			[](const Answer& answer)
			{
				return json::object{{keys::kType, Answer::kType}, {keys::kOption, answer.option}};
			},
		}, message));
	}

	std::string Serialize(const ServerMessage& message)
	{
		return json::serialize(std::visit(Overloaded{
			[](const LoggedIn&)
			{
				return json::object{{keys::kType, LoggedIn::kType}};
			},
			[](const GameStarted& game)
			{
				return json::object{
					{keys::kType, GameStarted::kType},
					{keys::kOpponents, ToArray(game.opponents)},
					{keys::kQuestion, game.question},
					{keys::kOptions, ToArray(game.options)},
				};
			},
			[](const AnswerChecked& answer)
			{
				return json::object{{keys::kType, AnswerChecked::kType}, {keys::kCorrect, answer.correct}};
			},
			[](const OpponentForfeit& opponent)
			{
				return json::object{{keys::kType, OpponentForfeit::kType}, {keys::kName, opponent.name}};
			},
			[](const KeepAlive& keepAlive)
			{
				return json::object{{keys::kType, KeepAlive::kType}, {keys::kNextMs, keepAlive.next.count()}};
			},
			[](const Error& error)
			{
				return json::object{{keys::kType, Error::kType}, {keys::kCode, ErrorName(error.code)}};
			},
		}, message));
	}

	std::expected<ClientMessage, ErrorCode> ParseClientMessage(std::string_view text)
	{
		return Parse(text, kMaxClientMessageBytes, kClientParsers);
	}

	std::expected<ServerMessage, ErrorCode> ParseServerMessage(std::string_view text)
	{
		return Parse(text, kMaxServerMessageBytes, kServerParsers);
	}
}
