#pragma once

#include "protocol/Messages.h"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace CLI
{
	class App;
}

namespace quiz
{
	// What can be set on the command line of the server. CLI11 reads it.
	struct Options
	{
		// The names of the options, for everything that mentions them.
		static constexpr std::string_view kAddress = "--address";
		static constexpr std::string_view kPort = "--port";
		static constexpr std::string_view kDatabase = "--database";
		static constexpr std::string_view kImportQuestions = "--import-questions";
		static constexpr std::string_view kWebClient = "--web-client";

		std::string address = "127.0.0.1";
		std::uint16_t port = protocol::kDefaultPort;
		std::filesystem::path database = "quiz.db";
		std::optional<std::filesystem::path> importQuestions;
		std::optional<std::filesystem::path> webClient;

		// Makes the command line set these options, which have to outlive it.
		void AddTo(CLI::App& commandLine);
	};
}
