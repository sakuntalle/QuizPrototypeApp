#include "server/Options.h"
#include "tests/Printing.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <string>
#include <string_view>
#include <vector>

using quiz::Options;
using Catch::Matchers::ContainsSubstring;

namespace
{
	// All of these are literals, so they end with a zero, as main() gets them.
	[[nodiscard]] std::expected<Options, std::string> Parse(const std::vector<std::string_view>& arguments)
	{
		std::vector<const char*> pointers;
		for (const std::string_view argument : arguments)
		{
			pointers.push_back(argument.data());
		}
		return Options::Parse(pointers);
	}
}

TEST_CASE("The options of the server have defaults", "[options]")
{
	const auto options = Parse({});
	REQUIRE(options);
	CHECK(options->address == "127.0.0.1");
	CHECK(options->port == quiz::protocol::kDefaultPort);
	CHECK(options->database == "quiz.db");
	CHECK(options->importQuestions == std::nullopt);
	CHECK(options->webClient == std::nullopt);
	CHECK_FALSE(options->help);
}

TEST_CASE("The options of the server can all be set", "[options]")
{
	const auto options = Parse({
		Options::kAddress, "::1",
		Options::kPort, "0",
		Options::kDatabase, "a b.db",
		Options::kImportQuestions, "q.txt",
		Options::kWebClient, "site",
		Options::kHelp,
	});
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
	CHECK_THAT(Parse({Options::kPort}).error(), ContainsSubstring(std::string(Options::kPort) + " needs a value"));
	for (const char* port : {"", "x", "80x", "-1", "65536"})
	{
		CAPTURE(port);
		CHECK_THAT(Parse({Options::kPort, port}).error(), ContainsSubstring("not a port number"));
	}
}

TEST_CASE("The help explains every option of the server", "[options]")
{
	for (const std::string_view name : {Options::kAddress, Options::kPort, Options::kDatabase,
		Options::kImportQuestions, Options::kWebClient, Options::kHelp})
	{
		CHECK_THAT(Options::Help(), ContainsSubstring("  " + std::string(name) + " "));
	}
}
