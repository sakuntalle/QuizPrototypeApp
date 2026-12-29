#pragma once

#include <array>
#include <chrono>
#include <cstddef>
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
//                    <-----------   OpponentLeft, if one disconnects
//                    <-----------   KeepAlive, at the login and regularly after it
//
// The server sends Error when it can't accept a message.
namespace quiz::protocol
{
	// Sent with Login. Raise it when a change breaks older clients.
	inline constexpr int kVersion = 1;

	// Longer messages are rejected without being parsed.
	inline constexpr std::size_t kMaxClientMessageBytes = 1024;
	inline constexpr std::size_t kMaxServerMessageBytes = 16 * 1024;

	inline constexpr std::size_t kMaxNameBytes = 64;
	inline constexpr std::size_t kOptionCount = 4;

	struct Login
	{
		std::string name;

		bool operator==(const Login&) const = default;
	};

	struct Answer
	{
		// Index of the chosen option, below kOptionCount.
		std::size_t option = 0;

		bool operator==(const Answer&) const = default;
	};

	struct LoggedIn
	{
		bool operator==(const LoggedIn&) const = default;
	};

	// The correct option is deliberately not part of this message.
	struct GameStarted
	{
		std::vector<std::string> opponents;
		std::string question;
		std::array<std::string, kOptionCount> options;

		bool operator==(const GameStarted&) const = default;
	};

	struct AnswerChecked
	{
		bool correct = false;

		bool operator==(const AnswerChecked&) const = default;
	};

	struct OpponentLeft
	{
		std::string name;

		bool operator==(const OpponentLeft&) const = default;
	};

	// Says that the connection still works, for a client that hears nothing else.
	// WebSocket has pings for this, but browsers don't tell pages about them.
	struct KeepAlive
	{
		// The next one is sent after this time. Above zero, up to kMaxKeepAlive.
		std::chrono::milliseconds next = std::chrono::seconds(10);

		bool operator==(const KeepAlive&) const = default;
	};

	inline constexpr std::chrono::milliseconds kMaxKeepAlive = std::chrono::hours(1);

	enum class ErrorCode
	{
		BadMessage,
		UnsupportedVersion,
		BadName,
		NotInGame
	};

	struct Error
	{
		ErrorCode code = ErrorCode::BadMessage;

		bool operator==(const Error&) const = default;
	};

	using ClientMessage = std::variant<Login, Answer>;
	using ServerMessage = std::variant<LoggedIn, GameStarted, AnswerChecked, OpponentLeft, KeepAlive, Error>;

	[[nodiscard]] std::string Serialize(const ClientMessage& message);
	[[nodiscard]] std::string Serialize(const ServerMessage& message);

	// These accept any input, including garbage. Unknown fields are ignored.
	[[nodiscard]] std::expected<ClientMessage, ErrorCode> ParseClientMessage(std::string_view text);
	[[nodiscard]] std::expected<ServerMessage, ErrorCode> ParseServerMessage(std::string_view text);
}
