#pragma once

#include "core/GameHub.h"
#include "server/Session.h"

#include <boost/asio.hpp>

#include <chrono>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace quiz
{
	// Accepts players and connects them to the game. Runs on one thread, the
	// one that runs the executor, and must outlive that run.
	class GameServer
	{
	public:
		struct Settings
		{
			boost::asio::ip::address address = boost::asio::ip::address_v4::loopback();
			std::uint16_t port = 2016; // 0 for any free one
			// For a connected client to log in.
			std::chrono::milliseconds loginTimeout = std::chrono::seconds(10);
			Session::Timeouts timeouts;
		};

		GameServer(boost::asio::any_io_executor executor, GameHub hub, Settings settings);

		// Returns the port, or a message if the server can't listen.
		[[nodiscard]] std::expected<std::uint16_t, std::string> Start();

		// Stops accepting players and says goodbye to the connected ones.
		void Stop();

	private:
		[[nodiscard]] boost::asio::awaitable<void> Accept();
		[[nodiscard]] boost::asio::awaitable<void> Serve(boost::asio::ip::tcp::socket socket);

		void Handle(Session& session, std::optional<PlayerId>& player, const std::string& text);
		void Reject(Session& session, protocol::ErrorCode code);
		void Deliver(std::span<const Outgoing> messages);

		boost::asio::any_io_executor m_executor;
		GameHub m_hub;
		Settings m_settings;
		boost::asio::ip::tcp::acceptor m_acceptor;
		// Serve() owns the sessions, and removes them from here before they end.
		std::unordered_set<Session*> m_sessions;
		std::unordered_map<PlayerId, Session*> m_players;
	};
}
