#include "protocol/Messages.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <random>
#include <string>
#include <vector>

using namespace quiz::protocol;

namespace
{
	std::string LoginText(const std::string& name)
	{
		return Serialize(ClientMessage{Login{name}});
	}
}

TEST(BadInput, IsRejected)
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
		R"({"type":7})",
		R"({"type":"unknown"})",
		R"({"type":"answer"})",
		R"({"type":"answer","option":-1})",
		R"({"type":"answer","option":4})",
		R"({"type":"answer","option":1.5})",
		R"({"type":"answer","option":"1"})",
		R"({"type":"answer","option":99999999999999999999})",
		R"({"type":"answer","option":1} trailing)",
		R"({"type":"game_started"})",
		R"({"type":"game_started","opponents":[],"question":"?","options":["1","2","3"]})",
		R"({"type":"game_started","opponents":[],"question":"?","options":["1","2","3",4]})",
		R"({"type":"game_started","opponents":"Ana","question":"?","options":["1","2","3","4"]})",
		R"({"type":"answer_checked","correct":"yes"})",
		R"({"type":"opponent_left"})",
		R"({"type":"error"})",
		R"({"type":"error","code":"unknown"})",
		"{\"type\":\"opponent_left\",\"name\":\"\xff\xfe\"}",
		std::string("\0\0\0\0", 4),
	})
	{
		EXPECT_EQ(ParseClientMessage(text), std::unexpected(ErrorCode::BadMessage)) << text;
		EXPECT_EQ(ParseServerMessage(text), std::unexpected(ErrorCode::BadMessage)) << text;
	}
}

TEST(BadInput, EachSideRejectsItsOwnMessages)
{
	EXPECT_EQ(ParseClientMessage(Serialize(ServerMessage{LoggedIn{}})), std::unexpected(ErrorCode::BadMessage));
	EXPECT_EQ(ParseServerMessage(Serialize(ClientMessage{Answer{1}})), std::unexpected(ErrorCode::BadMessage));
}

TEST(BadInput, OtherVersionsAreRejected)
{
	for (const std::string& text : std::vector<std::string>{
		R"({"type":"login","name":"Ana"})",
		R"({"type":"login","name":"Ana","version":0})",
		R"({"type":"login","name":"Ana","version":2})",
		R"({"type":"login","name":"Ana","version":"1"})",
	})
	{
		EXPECT_EQ(ParseClientMessage(text), std::unexpected(ErrorCode::UnsupportedVersion)) << text;
	}
}

TEST(BadInput, NamesHaveALimit)
{
	EXPECT_TRUE(ParseClientMessage(LoginText(std::string(kMaxNameBytes, 'a'))));
	EXPECT_EQ(ParseClientMessage(LoginText(std::string(kMaxNameBytes + 1, 'a'))), std::unexpected(ErrorCode::BadName));
	EXPECT_EQ(ParseClientMessage(LoginText("")), std::unexpected(ErrorCode::BadName));
	EXPECT_EQ(ParseClientMessage(R"({"type":"login","version":1})"), std::unexpected(ErrorCode::BadName));
	// The longest name still fits when every character has to be escaped.
	EXPECT_TRUE(ParseClientMessage(LoginText(std::string(kMaxNameBytes, '\x01'))));
}

// The old code copied messages into a fixed buffer without checking the size.
TEST(BadInput, OversizedMessagesAreRejected)
{
	const std::string answer = R"({"type":"answer","option":1})";
	const auto padded = [&](std::size_t size) { return answer + std::string(size - answer.size(), ' '); };

	EXPECT_TRUE(ParseClientMessage(padded(kMaxClientMessageBytes)));
	EXPECT_EQ(ParseClientMessage(padded(kMaxClientMessageBytes + 1)), std::unexpected(ErrorCode::BadMessage));
	EXPECT_EQ(ParseServerMessage(std::string(10'000'000, '[')), std::unexpected(ErrorCode::BadMessage));
}

TEST(BadInput, DeepNestingIsRejected)
{
	EXPECT_EQ(ParseClientMessage(std::string(kMaxClientMessageBytes, '[')), std::unexpected(ErrorCode::BadMessage));
}

// Damages valid messages at random. Whatever is still accepted has to be a
// message that we could have sent.
TEST(BadInput, DamagedMessagesNeverConfuseTheParser)
{
	const std::vector<std::string> originals{
		LoginText("Ana"),
		Serialize(ClientMessage{Answer{2}}),
		Serialize(ServerMessage{GameStarted{{"Ana"}, "2 + 2?", {"3", "4", "5", "6"}}}),
		Serialize(ServerMessage{OpponentLeft{"Ana"}}),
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
		if (const auto message = ParseClientMessage(text))
		{
			ASSERT_EQ(ParseClientMessage(Serialize(*message)), *message) << text;
		}
		if (const auto message = ParseServerMessage(text))
		{
			ASSERT_EQ(ParseServerMessage(Serialize(*message)), *message) << text;
		}
	}
}
