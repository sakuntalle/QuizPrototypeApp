#include "protocol/Messages.h"
#include "tests/Printing.h"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <string>

using namespace quiz::protocol;

namespace
{
	const GameStarted kGame{{"Ana", "Bogdan"}, "What is 2 + 2?", {"3", "4", "5", "6"}};
}

TEST_CASE("Client messages survive a round trip", "[messages]")
{
	for (const ClientMessage& message : {ClientMessage{Login{"Ana"}}, ClientMessage{Answer{0}}, ClientMessage{Answer{3}}})
	{
		const std::string text = Serialize(message);
		CAPTURE(text);
		CHECK(ParseClientMessage(text) == message);
	}
}

TEST_CASE("Server messages survive a round trip", "[messages]")
{
	for (const ServerMessage& message : {
		ServerMessage{LoggedIn{}},
		ServerMessage{kGame},
		ServerMessage{AnswerChecked{true}},
		ServerMessage{AnswerChecked{false}},
		ServerMessage{OpponentLeft{"Ana"}},
		ServerMessage{KeepAlive{std::chrono::milliseconds(1)}},
		ServerMessage{KeepAlive{kMaxKeepAlive}},
		ServerMessage{Error{ErrorCode::BadMessage}},
		ServerMessage{Error{ErrorCode::UnsupportedVersion}},
		ServerMessage{Error{ErrorCode::BadName}},
		ServerMessage{Error{ErrorCode::NotInGame}},
	})
	{
		const std::string text = Serialize(message);
		CAPTURE(text);
		CHECK(ParseServerMessage(text) == message);
	}
}

// The old format split questions on '|', so these characters broke it.
TEST_CASE("Text in messages may contain any character", "[messages]")
{
	const std::string text = "a|b,c \"quoted\" \\ \n\t ăîșț 日本 🎉";
	CHECK(ParseClientMessage(Serialize(ClientMessage{Login{text}})) == ClientMessage{Login{text}});

	const ServerMessage game = GameStarted{{text}, text, {text, text, text, text}};
	CHECK(ParseServerMessage(Serialize(game)) == game);
}

// Pins the format, so a change that breaks released clients is noticed.
TEST_CASE("Messages have a stable format", "[messages]")
{
	CHECK(Serialize(ClientMessage{Login{"Ana"}}) == R"({"type":"login","version":1,"name":"Ana"})");
	CHECK(Serialize(ClientMessage{Answer{2}}) == R"({"type":"answer","option":2})");
	CHECK(Serialize(ServerMessage{LoggedIn{}}) == R"({"type":"logged_in"})");
	CHECK(Serialize(ServerMessage{kGame}) == R"({"type":"game_started","opponents":["Ana","Bogdan"],"question":"What is 2 + 2?","options":["3","4","5","6"]})");
	CHECK(Serialize(ServerMessage{AnswerChecked{true}}) == R"({"type":"answer_checked","correct":true})");
	CHECK(Serialize(ServerMessage{OpponentLeft{"Ana"}}) == R"({"type":"opponent_left","name":"Ana"})");
	CHECK(Serialize(ServerMessage{KeepAlive{std::chrono::seconds(10)}}) == R"({"type":"keep_alive","next_ms":10000})");
	CHECK(Serialize(ServerMessage{Error{ErrorCode::NotInGame}}) == R"({"type":"error","code":"not_in_game"})");
}

TEST_CASE("Unknown fields in messages are ignored", "[messages]")
{
	CHECK(ParseClientMessage(R"({"type":"answer","option":1,"new":{"a":[1]}})") == ClientMessage{Answer{1}});
	CHECK(ParseServerMessage(R"({"type":"answer_checked","correct":true,"points":5})") == ServerMessage{AnswerChecked{true}});
}
