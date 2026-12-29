#include "server/Options.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <format>

namespace quiz
{
	namespace
	{
		using Result = std::expected<void, std::string>;

		[[nodiscard]] Result SetPort(Options& options, std::string_view value)
		{
			const char* const end = value.data() + value.size();
			const auto [parsed, error] = std::from_chars(value.data(), end, options.port);
			if (error != std::errc{} || parsed != end)
			{
				return std::unexpected(std::format("{} is not a port number", value));
			}
			return {};
		}

		// Sets an option that any text is good for.
		template <auto Member>
		[[nodiscard]] Result Set(Options& options, std::string_view value)
		{
			options.*Member = value;
			return {};
		}

		// The options that are followed by a value. Help() explains them.
		struct ValueOption
		{
			std::string_view name;
			Result (*set)(Options& options, std::string_view value);
		};

		constexpr std::array kValueOptions{
			ValueOption{.name = Options::kAddress, .set = Set<&Options::address>},
			ValueOption{.name = Options::kPort, .set = SetPort},
			ValueOption{.name = Options::kDatabase, .set = Set<&Options::database>},
			ValueOption{.name = Options::kImportQuestions, .set = Set<&Options::importQuestions>},
			ValueOption{.name = Options::kWebClient, .set = Set<&Options::webClient>},
		};
	}

	std::string Options::Help()
	{
		const Options defaults;
		std::string text = "Usage: quiz_server [options]\n\n";
		const auto add = [&text](std::string_view name, std::string_view value, std::string_view explanation)
		{
			text += std::format("  {:<27}{}\n", std::format("{} {}", name, value), explanation);
		};
		add(kAddress, "<ip>", std::format("listen on this address (default: {}, this computer only)", defaults.address));
		add(kPort, "<number>", std::format("listen on this port, 0 for any free one (default: {})", defaults.port));
		add(kDatabase, "<file>", std::format("where the questions are kept (default: {})", defaults.database.string()));
		add(kImportQuestions, "<file>", "add these questions if the database has none");
		add(kWebClient, "<folder>", "also send this web client to browsers, on the same port");
		add(kHelp, "", "show this text");
		return text;
	}

	std::expected<Options, std::string> Options::Parse(std::span<const char* const> arguments)
	{
		Options options;
		for (std::size_t i = 0; i < arguments.size(); ++i)
		{
			const std::string_view name = arguments[i];
			if (name == Options::kHelp)
			{
				options.help = true;
				continue;
			}
			const auto option = std::ranges::find(kValueOptions, name, &ValueOption::name);
			if (option == kValueOptions.end())
			{
				return std::unexpected(std::format("unknown option {}", name));
			}
			if (++i == arguments.size())
			{
				return std::unexpected(std::format("{} needs a value", name));
			}
			if (const Result set = option->set(options, arguments[i]); !set)
			{
				return std::unexpected(set.error());
			}
		}
		return options;
	}
}
