#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

// The messages that the clients and the server exchange, as JSON text.
//
//   client                          server
//   Login            ----------->
//                    <-----------   LoggedIn
//                    <-----------   GameStarted, once enough players wait
//   Answer           ----------->
//                    <-----------   AnswerChecked
//                    <-----------   OpponentForfeit, if one disconnects
//                    <-----------   KeepAlive, at the login and regularly after it
//
// The server sends Error when it can't accept a message. The kType of a message is
// its "type" in the JSON text, and Keys.h has the names of the fields.
namespace quiz::protocol
{
	// Sent with Login. Raise it when a change breaks older clients.
	inline constexpr int kVersion = 1;

	// Where servers listen, unless they are told otherwise.
	inline constexpr std::uint16_t kDefaultPort = 2016;

	// Longer messages are rejected without being parsed.
	inline constexpr std::size_t kMaxClientMessageBytes = 1024;
	inline constexpr std::size_t kMaxServerMessageBytes = 16 * 1024;

	inline constexpr std::size_t kMaxNameBytes = 64;
	inline constexpr std::size_t kOptionCount = 4;

	struct Login
	{
		static constexpr std::string_view kType = "login";

		std::string name;

		[[nodiscard]] bool operator==(const Login&) const = default;
	};

	struct Answer
	{
		static constexpr std::string_view kType = "answer";

		// Index of the chosen option, below kOptionCount.
		std::size_t option = 0;

		[[nodiscard]] bool operator==(const Answer&) const = default;
	};

	struct LoggedIn
	{
		static constexpr std::string_view kType = "logged_in";

		[[nodiscard]] bool operator==(const LoggedIn&) const = default;
	};

	// The correct option is deliberately not part of this message.
	struct GameStarted
	{
		static constexpr std::string_view kType = "game_started";

		std::vector<std::string> opponents;
		std::string question;
		std::array<std::string, kOptionCount> options;

		[[nodiscard]] bool operator==(const GameStarted&) const = default;
	};

	struct AnswerChecked
	{
		static constexpr std::string_view kType = "answer_checked";

		bool correct = false;

		[[nodiscard]] bool operator==(const AnswerChecked&) const = default;
	};

	struct OpponentForfeit
	{
		static constexpr std::string_view kType = "opponent_forfeit";

		std::string name;

		[[nodiscard]] bool operator==(const OpponentForfeit&) const = default;
	};

	// Says that the connection still works, for a client that hears nothing else.
	// WebSocket has pings for this, but browsers don't tell pages about them.
	struct KeepAlive
	{
		static constexpr std::string_view kType = "keep_alive";

		// The next one is sent after this time. Above zero, up to kMaxKeepAlive.
		std::chrono::milliseconds next = std::chrono::seconds(10);

		[[nodiscard]] bool operator==(const KeepAlive&) const = default;
	};

	inline constexpr std::chrono::milliseconds kMaxKeepAlive = std::chrono::hours(1);

	enum class ErrorCode : std::uint8_t
	{
		InvalidMessage,
		UnsupportedVersion,
		BadName,
		NotInGame
	};

	struct Error
	{
		static constexpr std::string_view kType = "error";

		ErrorCode code = ErrorCode::InvalidMessage;

		[[nodiscard]] bool operator==(const Error&) const = default;
	};

	// The "code" of an Error in the JSON text.
	[[nodiscard]] std::string_view ErrorName(ErrorCode code);

	using ClientMessage = std::variant<Login, Answer>;
	using ServerMessage = std::variant<LoggedIn, GameStarted, AnswerChecked, OpponentForfeit, KeepAlive, Error>;

	[[nodiscard]] std::string Serialize(const ClientMessage& message);
	[[nodiscard]] std::string Serialize(const ServerMessage& message);

	// These accept any input, including garbage. Unknown fields are ignored.
	[[nodiscard]] std::expected<ClientMessage, ErrorCode> ParseClientMessage(std::string_view text);
	[[nodiscard]] std::expected<ServerMessage, ErrorCode> ParseServerMessage(std::string_view text);
}
