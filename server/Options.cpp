#include "server/Options.h"

#include <charconv>
#include <cstddef>
#include <format>

namespace quiz
{
	std::expected<Options, std::string> Options::Parse(std::span<const char* const> arguments)
	{
		Options options;
		for (std::size_t i = 0; i < arguments.size(); ++i)
		{
			const std::string_view name = arguments[i];
			if (name == "--help")
			{
				options.help = true;
				continue;
			}
			if (name != "--address" && name != "--port" && name != "--database"
				&& name != "--import-questions" && name != "--web-client")
			{
				return std::unexpected(std::format("unknown option {}", name));
			}
			if (++i == arguments.size())
			{
				return std::unexpected(std::format("{} needs a value", name));
			}

			const std::string_view value = arguments[i];
			if (name == "--address")
			{
				options.address = value;
			}
			else if (name == "--database")
			{
				options.database = value;
			}
			else if (name == "--import-questions")
			{
				options.importQuestions = value;
			}
			else if (name == "--web-client")
			{
				options.webClient = value;
			}
			else
			{
				const char* const end = value.data() + value.size();
				const auto [parsed, error] = std::from_chars(value.data(), end, options.port);
				if (error != std::errc{} || parsed != end)
				{
					return std::unexpected(std::format("{} is not a port number", value));
				}
			}
		}
		return options;
	}
}
