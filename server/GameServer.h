#pragma once

#include "core/GameHub.h"
#include "server/Session.h"
#include "server/WebFiles.h"
#include "server/WebRequests.h"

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
	// Accepts players and connects them to the game. Also sends the web client
	// to browsers, on the same port. Runs on one thread, the one that runs the
	// executor, and must outlive that run.
	class GameServer
	{
	public:
		struct Settings
		{
			boost::asio::ip::address address = boost::asio::ip::address_v4::loopback();
			std::uint16_t port = protocol::kDefaultPort; // 0 for any free one
			// For a connected client to log in.
			std::chrono::milliseconds loginTimeout = std::chrono::seconds(10);
			// Between two messages that tell a player that the server is still there.
			std::chrono::milliseconds keepAlive = std::chrono::seconds(10);
			Session::Timeouts timeouts{};
			// Empty to have no web client.
			WebFiles webFiles{};
		};

		GameServer(boost::asio::any_io_executor executor, GameHub hub, Settings settings);

		// Returns the port, or a message if the server can't listen.
		[[nodiscard]] std::expected<std::uint16_t, std::string> Start();

		// Stops accepting players and says goodbye to the connected ones.
		void Stop();

	private:
		[[nodiscard]] boost::asio::awaitable<void> Accept();
		[[nodiscard]] boost::asio::awaitable<void> Serve(boost::asio::ip::tcp::socket socket);
		[[nodiscard]] boost::asio::awaitable<void> Play(boost::asio::ip::tcp::socket socket, WebRequest request);

		[[nodiscard]] boost::asio::awaitable<void> KeepPlayersInformed();

		void Handle(Session& session, std::optional<PlayerId>& player, const std::string& text);
		void Reject(Session& session, protocol::ErrorCode code);
		void Deliver(std::span<const Outgoing> messages);

		boost::asio::any_io_executor m_executor;
		GameHub m_hub;
		Settings m_settings;
		boost::asio::ip::tcp::acceptor m_acceptor;
		boost::asio::steady_timer m_keepAliveTimer;
		// The connections that aren't in a session (yet). Serve() owns them, and
		// removes them from here before they end.
		std::unordered_set<boost::beast::tcp_stream*> m_visitors;
		// Play() owns the sessions, and removes them from here before they end.
		std::unordered_set<Session*> m_sessions;
		std::unordered_map<PlayerId, Session*> m_players;
	};
}
