#include "server/Options.h"

#include <gmock/gmock.h>

#include <vector>

using quiz::Options;
using testing::HasSubstr;

namespace
{
	std::expected<Options, std::string> Parse(const std::vector<const char*>& arguments)
	{
		return Options::Parse(arguments);
	}
}

TEST(Options, HaveDefaults)
{
	const auto options = Parse({});
	ASSERT_TRUE(options);
	EXPECT_EQ(options->address, "127.0.0.1");
	EXPECT_EQ(options->port, 2016);
	EXPECT_EQ(options->database, "quiz.db");
	EXPECT_EQ(options->importQuestions, std::nullopt);
	EXPECT_FALSE(options->help);
}

TEST(Options, CanAllBeSet)
{
	const auto options = Parse({"--address", "::1", "--port", "0", "--database", "a b.db", "--import-questions", "q.txt", "--help"});
	ASSERT_TRUE(options) << options.error();
	EXPECT_EQ(options->address, "::1");
	EXPECT_EQ(options->port, 0);
	EXPECT_EQ(options->database, "a b.db");
	EXPECT_EQ(options->importQuestions, "q.txt");
	EXPECT_TRUE(options->help);
}

TEST(Options, MistakesAreExplained)
{
	EXPECT_THAT(Parse({"--prot", "1"}).error(), HasSubstr("unknown option --prot"));
	EXPECT_THAT(Parse({"--port"}).error(), HasSubstr("--port needs a value"));
	for (const char* port : {"", "x", "80x", "-1", "65536"})
	{
		EXPECT_THAT(Parse({"--port", port}).error(), HasSubstr("not a port number")) << port;
	}
}
