#pragma once

#include "server/WebFiles.h"

#include <boost/asio.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>

#include <chrono>
#include <optional>

namespace quiz
{
	using WebRequest = boost::beast::http::request<boost::beast::http::empty_body>;

	// Sends the files that a browser asks for. Ends when the other side leaves,
	// or when it asks for a WebSocket connection, and then returns that request.
	// The timeout is for each step: a slow download may take longer, as long as
	// it moves.
	[[nodiscard]] boost::asio::awaitable<std::optional<WebRequest>> AnswerWebRequests(
		boost::beast::tcp_stream& stream, const WebFiles& files, std::chrono::milliseconds timeout);
}
