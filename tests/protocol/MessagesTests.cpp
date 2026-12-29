#include "protocol/Messages.h"
#include "tests/MessageText.h"
#include "tests/Printing.h"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <string>

using namespace quiz::protocol;

namespace
{
	const GameStarted kGame{.opponents = {"Ana", "Bogdan"}, .question = "What is 2 + 2?", .options = {"3", "4", "5", "6"}};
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
		ServerMessage{OpponentForfeit{"Ana"}},
		ServerMessage{KeepAlive{std::chrono::milliseconds(1)}},
		ServerMessage{KeepAlive{kMaxKeepAlive}},
		ServerMessage{Error{ErrorCode::InvalidMessage}},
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

	const ServerMessage game = GameStarted{.opponents = {text}, .question = text, .options = {text, text, text, text}};
	CHECK(ParseServerMessage(Serialize(game)) == game);
}

TEST_CASE("Messages are written with all of their fields", "[messages]")
{
	const std::string version = std::to_string(kVersion);
	CHECK(Serialize(ClientMessage{Login{"Ana"}}) == MessageText(Login::kType, {{keys::kVersion, version}, {keys::kName, Quoted("Ana")}}));
	CHECK(Serialize(ClientMessage{Answer{2}}) == MessageText(Answer::kType, {{keys::kOption, "2"}}));
	CHECK(Serialize(ServerMessage{LoggedIn{}}) == MessageText(LoggedIn::kType));
	CHECK(Serialize(ServerMessage{kGame}) == MessageText(GameStarted::kType, {
		{keys::kOpponents, R"(["Ana","Bogdan"])"},
		{keys::kQuestion, Quoted("What is 2 + 2?")},
		{keys::kOptions, R"(["3","4","5","6"])"},
	}));
	CHECK(Serialize(ServerMessage{AnswerChecked{true}}) == MessageText(AnswerChecked::kType, {{keys::kCorrect, "true"}}));
	CHECK(Serialize(ServerMessage{OpponentForfeit{"Ana"}}) == MessageText(OpponentForfeit::kType, {{keys::kName, Quoted("Ana")}}));
	CHECK(Serialize(ServerMessage{KeepAlive{std::chrono::seconds(10)}}) == MessageText(KeepAlive::kType, {{keys::kNextMs, "10000"}}));
	for (const ErrorCode code : {ErrorCode::InvalidMessage, ErrorCode::UnsupportedVersion, ErrorCode::BadName, ErrorCode::NotInGame})
	{
		CHECK(Serialize(ServerMessage{Error{code}}) == MessageText(Error::kType, {{keys::kCode, Quoted(ErrorName(code))}}));
	}
}

TEST_CASE("Unknown fields in messages are ignored", "[messages]")
{
	CHECK(ParseClientMessage(MessageText(Answer::kType, {{keys::kOption, "1"}, {"new", R"({"a":[1]})"}})) == ClientMessage{Answer{1}});
	CHECK(ParseServerMessage(MessageText(AnswerChecked::kType, {{keys::kCorrect, "true"}, {"points", "5"}})) == ServerMessage{AnswerChecked{true}});
}
