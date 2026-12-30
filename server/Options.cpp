#include "server/Options.h"

#include <CLI/CLI.hpp>

#include <cstddef>

namespace quiz
{
	namespace
	{
		constexpr std::size_t kHelpColumnWidth = 40;
	}

	void Options::AddTo(CLI::App& commandLine)
	{
		// Otherwise an empty port would be 0, and an empty path would be ignored.
		const CLI::Validator hasText(
			[](const std::string& value) { return std::string(value.empty() ? "the value is empty" : ""); }, "");
		const auto add = [&](std::string_view name, auto& option, const char* value, const char* explanation)
		{
			return commandLine.add_option(std::string(name), option, explanation)->type_name(value)->check(hasText);
		};
		add(kAddress, address, "<ip>", "listen on this address; the default is for this computer only")->capture_default_str();
		add(kPort, port, "<number>", "listen on this port, 0 for any free one")->capture_default_str();
		add(kDatabase, database, "<file>", "where the questions are kept")->capture_default_str();
		add(kImportQuestions, importQuestions, "<file>", "add these questions if the database has none");
		add(kWebClient, webClient, "<folder>", "also send this web client to browsers, on the same port");
		commandLine.get_formatter()->column_width(kHelpColumnWidth);
	}
}
