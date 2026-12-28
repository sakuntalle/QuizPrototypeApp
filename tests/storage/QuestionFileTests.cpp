#include "storage/QuestionFile.h"

#include <gmock/gmock.h>

#include <fstream>
#include <sstream>
#include <string>

using quiz::Question;
using testing::AllOf;
using testing::HasSubstr;
using testing::IsEmpty;
using testing::SizeIs;

namespace
{
	std::expected<std::vector<Question>, std::string> Read(const std::string& text)
	{
		std::istringstream input(text);
		return quiz::ReadQuestions(input);
	}
}

TEST(QuestionFile, ReadsEveryField)
{
	const auto questions = Read("What is 2 + 2?,3,4,5,6,1\n");
	ASSERT_TRUE(questions) << questions.error();
	ASSERT_THAT(*questions, SizeIs(1));
	EXPECT_EQ(questions->front().text, "What is 2 + 2?");
	EXPECT_THAT(questions->front().options, testing::ElementsAre("3", "4", "5", "6"));
	EXPECT_EQ(questions->front().correctOption, 1u);
}

// A blank line used to crash the server.
TEST(QuestionFile, AcceptsBlankLinesAndWindowsLineEndings)
{
	const auto questions = Read("\r\nFirst?,a,b,c,d,0\r\n\r\n  \r\nSecond?,a,b,c,d,3");
	ASSERT_TRUE(questions) << questions.error();
	ASSERT_THAT(*questions, SizeIs(2));
	EXPECT_EQ(questions->back().correctOption, 3u);
}

TEST(QuestionFile, AnEmptyFileHasNoQuestions)
{
	const auto questions = Read("");
	ASSERT_TRUE(questions);
	EXPECT_THAT(*questions, IsEmpty());
}

TEST(QuestionFile, ErrorsNameTheLine)
{
	const std::string good = "First?,a,b,c,d,0\n";
	EXPECT_THAT(Read(good + "Second?,a,b,c,1").error(), AllOf(HasSubstr("line 2"), HasSubstr("found 5")));
	EXPECT_THAT(Read(good + "Second?,a,b,c,d,e,1").error(), AllOf(HasSubstr("line 2"), HasSubstr("found 7")));
	EXPECT_THAT(Read(good + "\nThird?,a,b,c,d,4").error(), AllOf(HasSubstr("line 3"), HasSubstr("0 to 3")));
	EXPECT_THAT(Read("First?,a,b,c,d,one").error(), HasSubstr("\"one\""));
	EXPECT_THAT(Read("First?,a,b,c,d,-1").error(), HasSubstr("\"-1\""));
	EXPECT_THAT(Read("First?,a,,c,d,1").error(), HasSubstr("empty"));
	EXPECT_THAT(Read("First\xff?,a,b,c,d,1").error(), HasSubstr("UTF-8"));
}

TEST(QuestionFile, TheQuestionsInThisRepositoryAreValid)
{
	std::ifstream file(QUIZ_QUESTIONS_FILE);
	ASSERT_TRUE(file);
	const auto questions = quiz::ReadQuestions(file);
	ASSERT_TRUE(questions) << questions.error();
	EXPECT_THAT(*questions, SizeIs(5));
}
