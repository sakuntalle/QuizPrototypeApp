#pragma once

#include "server/WebRequests.h"

#include <boost/asio.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>

#include <chrono>
#include <cstddef>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace quiz
{
	// One WebSocket connection. It carries text and knows nothing of the game.
	// Must be owned by a shared_ptr, and used from one thread only.
	class Session : public std::enable_shared_from_this<Session>
	{
	public:
		using CloseCode = boost::beast::websocket::close_code;

		struct Timeouts
		{
			// To open a connection, and to close one.
			std::chrono::milliseconds handshake = std::chrono::seconds(10);
			// Without any sign of life. A quiet client is pinged before that,
			// so only clients that are really gone run into it.
			std::chrono::milliseconds idle = std::chrono::seconds(60);
		};

		Session(boost::asio::ip::tcp::socket socket, const Timeouts& timeouts);

		// Accepts the other side's request for a WebSocket connection. Returns
		// false if that fails.
		[[nodiscard]] boost::asio::awaitable<bool> Open(const WebRequest& request);

		// Returns the next message, or nothing once the connection is closed.
		// A binary message, which no client of ours sends, is returned empty.
		[[nodiscard]] boost::asio::awaitable<std::optional<std::string>> Read();

		// Returns at once and sends in the background, in order.
		void Send(std::string text);

		// Closes the connection after everything passed to Send() is sent.
		void Close(CloseCode code, std::string_view reason);

	private:
		void StartWriting();
		[[nodiscard]] boost::asio::awaitable<void> Write();
		void Abort();

		boost::beast::websocket::stream<boost::asio::ip::tcp::socket> m_stream;
		boost::beast::flat_buffer m_buffer;
		std::deque<std::string> m_outgoing;
		std::optional<boost::beast::websocket::close_reason> m_closeReason;
		bool m_writing = false;
	};
}
