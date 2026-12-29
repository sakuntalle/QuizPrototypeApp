#pragma once

#include <cstdint>
#include <expected>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace quiz
{
	// The command line of the server.
	struct Options
	{
		static constexpr std::string_view kHelp =
			"Usage: quiz_server [options]\n"
			"\n"
			"  --address <ip>             listen on this address (default: 127.0.0.1, this computer only)\n"
			"  --port <number>            listen on this port, 0 for any free one (default: 2016)\n"
			"  --database <file>          where the questions are kept (default: quiz.db)\n"
			"  --import-questions <file>  add these questions if the database has none\n"
			"  --web-client <folder>      also send this web client to browsers, on the same port\n"
			"  --help                     show this text\n";

		std::string address = "127.0.0.1";
		std::uint16_t port = 2016;
		std::filesystem::path database = "quiz.db";
		std::optional<std::filesystem::path> importQuestions;
		std::optional<std::filesystem::path> webClient;
		bool help = false;

		// Takes the arguments without the program name. Returns a message on an error.
		[[nodiscard]] static std::expected<Options, std::string> Parse(std::span<const char* const> arguments);
	};
}
