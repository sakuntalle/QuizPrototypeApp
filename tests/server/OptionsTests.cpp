#include "server/Options.h"
#include "tests/Printing.h"

#include <CLI/CLI.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <expected>
#include <string>
#include <string_view>
#include <vector>

using quiz::Options;
using Catch::Matchers::ContainsSubstring;

namespace
{
	// Takes the arguments without the program name. Returns the message on an error.
	[[nodiscard]] std::expected<Options, std::string> Parse(const std::vector<std::string_view>& arguments)
	{
		// All of these are literals, so they end with a zero, as main() gets them.
		std::vector<const char*> pointers{"quiz_server"};
		for (const std::string_view argument : arguments)
		{
			pointers.push_back(argument.data());
		}

		Options options;
		CLI::App commandLine;
		options.AddTo(commandLine);
		try
		{
			commandLine.parse(static_cast<int>(pointers.size()), pointers.data());
		}
		catch (const CLI::ParseError& error)
		{
			return std::unexpected(error.what());
		}
		return options;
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
}

TEST_CASE("The options of the server can all be set", "[options]")
{
	const auto options = Parse({
		Options::kAddress, "::1",
		Options::kPort, "0",
		Options::kDatabase, "a b.db",
		Options::kImportQuestions, "q.txt",
		Options::kWebClient, "my site",
	});
	REQUIRE(options);
	CHECK(options->address == "::1");
	CHECK(options->port == 0);
	CHECK(options->database == "a b.db");
	CHECK(options->importQuestions == "q.txt");
	CHECK(options->webClient == "my site");
}

TEST_CASE("Mistakes in the options of the server are explained", "[options]")
{
	const auto checkMistake = [](const std::vector<std::string_view>& arguments)
	{
		CAPTURE(std::string(arguments.front()), std::string(arguments.back()));
		const auto options = Parse(arguments);
		REQUIRE_FALSE(options);
		CHECK_THAT(options.error(), ContainsSubstring(std::string(arguments.front())));
	};
	checkMistake({"--prot", "1"});
	checkMistake({"stray"});
	for (const std::string_view port : {"", "x", "80x", "-1", "65536"})
	{
		checkMistake({Options::kPort, port});
	}
	for (const std::string_view name : {Options::kAddress, Options::kPort, Options::kDatabase,
		Options::kImportQuestions, Options::kWebClient})
	{
		checkMistake({name});
		checkMistake({name, ""});
	}
}

TEST_CASE("The help explains every option of the server", "[options]")
{
	Options options;
	CLI::App commandLine;
	options.AddTo(commandLine);
	for (const std::string_view name : {Options::kAddress, Options::kPort, Options::kDatabase,
		Options::kImportQuestions, Options::kWebClient})
	{
		CHECK_THAT(commandLine.help(), ContainsSubstring("  " + std::string(name) + " "));
	}
}
