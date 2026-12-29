#include "server/Options.h"
#include "tests/Printing.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <vector>

using quiz::Options;
using Catch::Matchers::ContainsSubstring;

namespace
{
	std::expected<Options, std::string> Parse(const std::vector<const char*>& arguments)
	{
		return Options::Parse(arguments);
	}
}

TEST_CASE("The options of the server have defaults", "[options]")
{
	const auto options = Parse({});
	REQUIRE(options);
	CHECK(options->address == "127.0.0.1");
	CHECK(options->port == 2016);
	CHECK(options->database == "quiz.db");
	CHECK(options->importQuestions == std::nullopt);
	CHECK(options->webClient == std::nullopt);
	CHECK_FALSE(options->help);
}

TEST_CASE("The options of the server can all be set", "[options]")
{
	const auto options = Parse({"--address", "::1", "--port", "0", "--database", "a b.db", "--import-questions", "q.txt", "--web-client", "site", "--help"});
	REQUIRE(options);
	CHECK(options->address == "::1");
	CHECK(options->port == 0);
	CHECK(options->database == "a b.db");
	CHECK(options->importQuestions == "q.txt");
	CHECK(options->webClient == "site");
	CHECK(options->help);
}

TEST_CASE("Mistakes in the options of the server are explained", "[options]")
{
	CHECK_THAT(Parse({"--prot", "1"}).error(), ContainsSubstring("unknown option --prot"));
	CHECK_THAT(Parse({"--port"}).error(), ContainsSubstring("--port needs a value"));
	for (const char* port : {"", "x", "80x", "-1", "65536"})
	{
		CAPTURE(port);
		CHECK_THAT(Parse({"--port", port}).error(), ContainsSubstring("not a port number"));
	}
}
