#pragma once

#include "protocol/Messages.h"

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
		// The names of the options, for everything that mentions them.
		static constexpr std::string_view kAddress = "--address";
		static constexpr std::string_view kPort = "--port";
		static constexpr std::string_view kDatabase = "--database";
		static constexpr std::string_view kImportQuestions = "--import-questions";
		static constexpr std::string_view kWebClient = "--web-client";
		static constexpr std::string_view kHelp = "--help";

		std::string address = "127.0.0.1";
		std::uint16_t port = protocol::kDefaultPort;
		std::filesystem::path database = "quiz.db";
		std::optional<std::filesystem::path> importQuestions;
		std::optional<std::filesystem::path> webClient;
		bool help = false;

		// Explains the options, for the person who runs the server.
		[[nodiscard]] static std::string Help();

		// Takes the arguments without the program name. Returns a message on an error.
		[[nodiscard]] static std::expected<Options, std::string> Parse(std::span<const char* const> arguments);
	};
}
