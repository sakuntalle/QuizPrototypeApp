#include "protocol/Messages.h"

#include <gtest/gtest.h>

#include <string>

using namespace quiz::protocol;

namespace
{
	const GameStarted kGame{{"Ana", "Bogdan"}, "What is 2 + 2?", {"3", "4", "5", "6"}};
}

TEST(Messages, ClientMessagesSurviveARoundTrip)
{
	for (const ClientMessage& message : {ClientMessage{Login{"Ana"}}, ClientMessage{Answer{0}}, ClientMessage{Answer{3}}})
	{
		const std::string text = Serialize(message);
		EXPECT_EQ(ParseClientMessage(text), message) << text;
	}
}

TEST(Messages, ServerMessagesSurviveARoundTrip)
{
	for (const ServerMessage& message : {
		ServerMessage{LoggedIn{}},
		ServerMessage{kGame},
		ServerMessage{AnswerChecked{true}},
		ServerMessage{AnswerChecked{false}},
		ServerMessage{OpponentLeft{"Ana"}},
		ServerMessage{Error{ErrorCode::BadMessage}},
		ServerMessage{Error{ErrorCode::UnsupportedVersion}},
		ServerMessage{Error{ErrorCode::BadName}},
		ServerMessage{Error{ErrorCode::NotInGame}},
	})
	{
		const std::string text = Serialize(message);
		EXPECT_EQ(ParseServerMessage(text), message) << text;
	}
}

// The old format split questions on '|', so these characters broke it.
TEST(Messages, TextMayContainAnyCharacter)
{
	const std::string text = "a|b,c \"quoted\" \\ \n\t ăîșț 日本 🎉";
	EXPECT_EQ(ParseClientMessage(Serialize(ClientMessage{Login{text}})), ClientMessage{Login{text}});

	const ServerMessage game = GameStarted{{text}, text, {text, text, text, text}};
	EXPECT_EQ(ParseServerMessage(Serialize(game)), game);
}

// Pins the format, so a change that breaks released clients is noticed.
TEST(Messages, HaveAStableFormat)
{
	EXPECT_EQ(Serialize(ClientMessage{Login{"Ana"}}), R"({"type":"login","version":1,"name":"Ana"})");
	EXPECT_EQ(Serialize(ClientMessage{Answer{2}}), R"({"type":"answer","option":2})");
	EXPECT_EQ(Serialize(ServerMessage{LoggedIn{}}), R"({"type":"logged_in"})");
	EXPECT_EQ(Serialize(ServerMessage{kGame}),
		R"({"type":"game_started","opponents":["Ana","Bogdan"],"question":"What is 2 + 2?","options":["3","4","5","6"]})");
	EXPECT_EQ(Serialize(ServerMessage{AnswerChecked{true}}), R"({"type":"answer_checked","correct":true})");
	EXPECT_EQ(Serialize(ServerMessage{OpponentLeft{"Ana"}}), R"({"type":"opponent_left","name":"Ana"})");
	EXPECT_EQ(Serialize(ServerMessage{Error{ErrorCode::NotInGame}}), R"({"type":"error","code":"not_in_game"})");
}

TEST(Messages, UnknownFieldsAreIgnored)
{
	EXPECT_EQ(ParseClientMessage(R"({"type":"answer","option":1,"new":{"a":[1]}})"), ClientMessage{Answer{1}});
	EXPECT_EQ(ParseServerMessage(R"({"type":"answer_checked","correct":true,"points":5})"), ServerMessage{AnswerChecked{true}});
}
