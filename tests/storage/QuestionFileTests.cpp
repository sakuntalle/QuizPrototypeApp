#include "storage/QuestionFile.h"
#include "tests/Printing.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <array>
#include <fstream>
#include <sstream>
#include <string>

using quiz::Question;
using Catch::Matchers::ContainsSubstring;

namespace
{
	[[nodiscard]] std::expected<std::vector<Question>, std::string> Read(const std::string& text)
	{
		std::istringstream input(text);
		return quiz::ReadQuestions(input);
	}
}

TEST_CASE("Every field of a question file is read", "[question-file]")
{
	const auto questions = Read("What is 2 + 2?,3,4,5,6,1\n");
	REQUIRE(questions);
	REQUIRE(questions->size() == 1);
	CHECK(questions->front().text == "What is 2 + 2?");
	CHECK(questions->front().options == std::array<std::string, 4>{"3", "4", "5", "6"});
	CHECK(questions->front().correctOption == 1);
}

// A blank line used to crash the server.
TEST_CASE("A question file may have blank lines and Windows line endings", "[question-file]")
{
	const auto questions = Read("\r\nFirst?,a,b,c,d,0\r\n\r\n  \r\nSecond?,a,b,c,d,3");
	REQUIRE(questions);
	REQUIRE(questions->size() == 2);
	CHECK(questions->back().correctOption == 3);
}

TEST_CASE("An empty question file has no questions", "[question-file]")
{
	const auto questions = Read("");
	REQUIRE(questions);
	CHECK(questions->empty());
}

TEST_CASE("Errors in a question file name the line", "[question-file]")
{
	const std::string good = "First?,a,b,c,d,0\n";
	CHECK_THAT(Read(good + "Second?,a,b,c,1").error(), ContainsSubstring("line 2") && ContainsSubstring("found 5"));
	CHECK_THAT(Read(good + "Second?,a,b,c,d,e,1").error(), ContainsSubstring("line 2") && ContainsSubstring("found 7"));
	CHECK_THAT(Read(good + "\nThird?,a,b,c,d,4").error(), ContainsSubstring("line 3") && ContainsSubstring("0 to 3"));
	CHECK_THAT(Read("First?,a,b,c,d,one").error(), ContainsSubstring("\"one\""));
	CHECK_THAT(Read("First?,a,b,c,d,-1").error(), ContainsSubstring("\"-1\""));
	CHECK_THAT(Read("First?,a,,c,d,1").error(), ContainsSubstring("empty"));
	CHECK_THAT(Read("First\xff?,a,b,c,d,1").error(), ContainsSubstring("UTF-8"));
}

TEST_CASE("The questions in this repository are valid", "[question-file]")
{
	std::ifstream file(QUIZ_QUESTIONS_FILE);
	REQUIRE(file);
	const auto questions = quiz::ReadQuestions(file);
	REQUIRE(questions);
	CHECK(questions->size() == 5);
}
