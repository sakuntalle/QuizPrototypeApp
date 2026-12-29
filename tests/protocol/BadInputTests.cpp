#include "protocol/Messages.h"
#include "tests/MessageText.h"
#include "tests/Printing.h"

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <random>
#include <string>
#include <vector>

using namespace quiz::protocol;

namespace
{
	[[nodiscard]] std::string LoginText(const std::string& name)
	{
		return Serialize(ClientMessage{Login{name}});
	}
}

TEST_CASE("Text that is not a message is rejected", "[bad-input]")
{
	for (const std::string& text : std::vector<std::string>{
		"",
		" ",
		"not json",
		"{",
		"null",
		"[]",
		"42",
		"{}",
		JsonText({{keys::kType, "7"}}),
		MessageText("unknown"),
		MessageText(Answer::kType),
		MessageText(Answer::kType, {{keys::kOption, "-1"}}),
		MessageText(Answer::kType, {{keys::kOption, "4"}}),
		MessageText(Answer::kType, {{keys::kOption, "1.5"}}),
		MessageText(Answer::kType, {{keys::kOption, Quoted("1")}}),
		MessageText(Answer::kType, {{keys::kOption, "99999999999999999999"}}),
		MessageText(Answer::kType, {{keys::kOption, "1"}}) + " trailing",
		MessageText(GameStarted::kType),
		MessageText(GameStarted::kType, {{keys::kOpponents, "[]"}, {keys::kQuestion, Quoted("?")}, {keys::kOptions, R"(["1","2","3"])"}}),
		MessageText(GameStarted::kType, {{keys::kOpponents, "[]"}, {keys::kQuestion, Quoted("?")}, {keys::kOptions, R"(["1","2","3",4])"}}),
		MessageText(GameStarted::kType, {{keys::kOpponents, Quoted("Ana")}, {keys::kQuestion, Quoted("?")}, {keys::kOptions, R"(["1","2","3","4"])"}}),
		MessageText(AnswerChecked::kType, {{keys::kCorrect, Quoted("yes")}}),
		MessageText(OpponentForfeit::kType),
		MessageText(KeepAlive::kType),
		MessageText(KeepAlive::kType, {{keys::kNextMs, "0"}}),
		MessageText(KeepAlive::kType, {{keys::kNextMs, "-1"}}),
		MessageText(KeepAlive::kType, {{keys::kNextMs, std::to_string(kMaxKeepAlive.count() + 1)}}),
		MessageText(KeepAlive::kType, {{keys::kNextMs, Quoted("1")}}),
		MessageText(Error::kType),
		MessageText(Error::kType, {{keys::kCode, Quoted("unknown")}}),
		MessageText(OpponentForfeit::kType, {{keys::kName, Quoted("\xff\xfe")}}),
		std::string("\0\0\0\0", 4),
	})
	{
		CAPTURE(text);
		CHECK(ParseClientMessage(text) == std::unexpected(ErrorCode::InvalidMessage));
		CHECK(ParseServerMessage(text) == std::unexpected(ErrorCode::InvalidMessage));
	}
}

TEST_CASE("Each side rejects its own messages", "[bad-input]")
{
	CHECK(ParseClientMessage(Serialize(ServerMessage{LoggedIn{}})) == std::unexpected(ErrorCode::InvalidMessage));
	CHECK(ParseServerMessage(Serialize(ClientMessage{Answer{1}})) == std::unexpected(ErrorCode::InvalidMessage));
}

TEST_CASE("A login with another protocol version is rejected", "[bad-input]")
{
	for (const std::string& text : std::vector<std::string>{
		MessageText(Login::kType, {{keys::kName, Quoted("Ana")}}),
		MessageText(Login::kType, {{keys::kName, Quoted("Ana")}, {keys::kVersion, std::to_string(kVersion - 1)}}),
		MessageText(Login::kType, {{keys::kName, Quoted("Ana")}, {keys::kVersion, std::to_string(kVersion + 1)}}),
		MessageText(Login::kType, {{keys::kName, Quoted("Ana")}, {keys::kVersion, Quoted(std::to_string(kVersion))}}),
	})
	{
		CAPTURE(text);
		CHECK(ParseClientMessage(text) == std::unexpected(ErrorCode::UnsupportedVersion));
	}
}

TEST_CASE("Names have a limit", "[bad-input]")
{
	CHECK(ParseClientMessage(LoginText(std::string(kMaxNameBytes, 'a'))));
	CHECK(ParseClientMessage(LoginText(std::string(kMaxNameBytes + 1, 'a'))) == std::unexpected(ErrorCode::BadName));
	CHECK(ParseClientMessage(LoginText("")) == std::unexpected(ErrorCode::BadName));
	CHECK(ParseClientMessage(MessageText(Login::kType, {{keys::kVersion, std::to_string(kVersion)}})) == std::unexpected(ErrorCode::BadName));
	// The longest name still fits when every character has to be escaped.
	CHECK(ParseClientMessage(LoginText(std::string(kMaxNameBytes, '\x01'))));
}

// The old code copied messages into a fixed buffer without checking the size.
TEST_CASE("The parser rejects oversized messages", "[bad-input]")
{
	const std::string answer = MessageText(Answer::kType, {{keys::kOption, "1"}});
	const auto padded = [&](std::size_t size) { return answer + std::string(size - answer.size(), ' '); };

	CHECK(ParseClientMessage(padded(kMaxClientMessageBytes)));
	CHECK(ParseClientMessage(padded(kMaxClientMessageBytes + 1)) == std::unexpected(ErrorCode::InvalidMessage));
	CHECK(ParseServerMessage(std::string(10'000'000, '[')) == std::unexpected(ErrorCode::InvalidMessage));
}

TEST_CASE("Deep nesting is rejected", "[bad-input]")
{
	CHECK(ParseClientMessage(std::string(kMaxClientMessageBytes, '[')) == std::unexpected(ErrorCode::InvalidMessage));
}

// Damages valid messages at random. Whatever is still accepted has to be a
// message that we could have sent.
TEST_CASE("Damaged messages never confuse the parser", "[bad-input]")
{
	const std::vector<std::string> originals{
		LoginText("Ana"),
		Serialize(ClientMessage{Answer{2}}),
		Serialize(ServerMessage{GameStarted{.opponents = {"Ana"}, .question = "2 + 2?", .options = {"3", "4", "5", "6"}}}),
		Serialize(ServerMessage{OpponentForfeit{"Ana"}}),
		Serialize(ServerMessage{KeepAlive{}}),
		Serialize(ServerMessage{Error{ErrorCode::NotInGame}}),
	};
	std::mt19937 random(2016);
	const auto below = [&](std::size_t limit) { return std::uniform_int_distribution<std::size_t>(0, limit - 1)(random); };

	for (int round = 0; round < 50'000; ++round)
	{
		std::string text = originals[below(originals.size())];
		for (std::size_t damage = 1 + below(4); damage > 0 && !text.empty(); --damage)
		{
			const std::size_t position = below(text.size());
			switch (below(3))
			{
				case 0: text[position] = static_cast<char>(below(256)); break;
				case 1: text.erase(position, 1 + below(5)); break;
				default: text.insert(position, text.substr(below(text.size()), 1 + below(8))); break;
			}
		}
		CAPTURE(text);
		if (const auto message = ParseClientMessage(text))
		{
			REQUIRE(ParseClientMessage(Serialize(*message)) == *message);
		}
		if (const auto message = ParseServerMessage(text))
		{
			REQUIRE(ParseServerMessage(Serialize(*message)) == *message);
		}
	}
}
