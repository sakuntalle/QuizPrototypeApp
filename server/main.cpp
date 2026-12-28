#include "core/GameHub.h"
#include "server/GameServer.h"
#include "server/Options.h"
#include "storage/QuestionFile.h"
#include "storage/SqliteQuestionStore.h"

#include <boost/asio.hpp>

#include <chrono>
#include <csignal>
#include <cstddef>
#include <cstdio>
#include <exception>
#include <expected>
#include <format>
#include <fstream>
#include <memory>
#include <print>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace
{
	constexpr std::chrono::seconds kShutdownTime(5);

	std::expected<std::vector<quiz::Question>, std::string> LoadQuestions(const quiz::Options& options)
	{
		const auto store = quiz::SqliteQuestionStore::Open(options.database);
		if (!store)
		{
			return std::unexpected(store.error());
		}
		auto questions = (*store)->Load();
		if (!questions || !questions->empty())
		{
			return questions;
		}
		if (!options.importQuestions)
		{
			return std::unexpected(std::format("the database {} has no questions; add some with --import-questions",
				options.database.string()));
		}

		std::ifstream file(*options.importQuestions);
		if (!file)
		{
			return std::unexpected(std::format("cannot open {}", options.importQuestions->string()));
		}
		auto imported = quiz::ReadQuestions(file);
		if (!imported)
		{
			return std::unexpected(std::format("{}, {}", options.importQuestions->string(), imported.error()));
		}
		if (const auto added = (*store)->Add(*imported); !added)
		{
			return std::unexpected(added.error());
		}
		std::println("imported {} questions from {}", imported->size(), options.importQuestions->string());
		return imported;
	}

	std::expected<void, std::string> Run(const quiz::Options& options)
	{
		quiz::GameServer::Settings settings;
		settings.port = options.port;
		boost::system::error_code badAddress;
		settings.address = boost::asio::ip::make_address(options.address, badAddress);
		if (badAddress)
		{
			return std::unexpected(std::format("{} is not an IP address", options.address));
		}

		auto questions = LoadQuestions(options);
		if (!questions)
		{
			return std::unexpected(questions.error());
		}
		const std::size_t questionCount = questions->size();
		auto hub = quiz::GameHub::Create(std::move(*questions), {});
		if (!hub)
		{
			return std::unexpected(hub.error());
		}

		boost::asio::io_context context(1);
		quiz::GameServer server(context.get_executor(), std::move(*hub), settings);
		const auto port = server.Start();
		if (!port)
		{
			return std::unexpected(port.error());
		}
		std::println("listening on {} port {}, with {} questions", options.address, *port, questionCount);
		std::fflush(stdout);

		boost::asio::signal_set signals(context, SIGINT, SIGTERM);
		signals.async_wait([&context](const boost::system::error_code&, int) { context.stop(); });
		context.run();

		std::println("shutting down");
		std::fflush(stdout);
		server.Stop();
		context.restart();
		context.run_for(kShutdownTime);
		return {};
	}
}

int main(int argc, char* argv[])
try
{
	const std::span<const char* const> arguments(argv, static_cast<std::size_t>(argc));
	const auto options = quiz::Options::Parse(arguments.subspan(1));
	if (!options)
	{
		std::println(stderr, "quiz_server: {}\n\n{}", options.error(), quiz::Options::kHelp);
		return 2;
	}
	if (options->help)
	{
		std::print("{}", quiz::Options::kHelp);
		return 0;
	}
	if (const auto result = Run(*options); !result)
	{
		std::println(stderr, "quiz_server: {}", result.error());
		return 1;
	}
	return 0;
}
catch (const std::exception& error)
{
	std::println(stderr, "quiz_server: {}", error.what());
	return 1;
}
