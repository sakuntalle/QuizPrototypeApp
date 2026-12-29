#pragma once

#include "protocol/Messages.h"

#include <catch2/catch_tostring.hpp>

#include <expected>
#include <string>
#include <type_traits>

// Makes failed checks readable. Catch2 shows types that it doesn't know as {?}.
// Include this in every test that compares one of these.

template <>
struct Catch::StringMaker<quiz::protocol::ClientMessage>
{
	[[nodiscard]] static std::string convert(const quiz::protocol::ClientMessage& message) { return quiz::protocol::Serialize(message); }
};

template <>
struct Catch::StringMaker<quiz::protocol::ServerMessage>
{
	[[nodiscard]] static std::string convert(const quiz::protocol::ServerMessage& message) { return quiz::protocol::Serialize(message); }
};

template <>
struct Catch::StringMaker<quiz::protocol::ErrorCode>
{
	[[nodiscard]] static std::string convert(quiz::protocol::ErrorCode code)
	{
		return quiz::protocol::Serialize(quiz::protocol::ServerMessage{quiz::protocol::Error{code}});
	}
};

template <typename Error>
struct Catch::StringMaker<std::unexpected<Error>>
{
	[[nodiscard]] static std::string convert(const std::unexpected<Error>& unexpected)
	{
		return "error " + Catch::Detail::stringify(unexpected.error());
	}
};

template <typename Value, typename Error>
struct Catch::StringMaker<std::expected<Value, Error>>
{
	[[nodiscard]] static std::string convert(const std::expected<Value, Error>& expected)
	{
		if (!expected)
		{
			return "error " + Catch::Detail::stringify(expected.error());
		}
		if constexpr (std::is_void_v<Value>)
		{
			return "success";
		}
		else
		{
			return Catch::Detail::stringify(*expected);
		}
	}
};
