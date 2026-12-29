#pragma once

#include "protocol/Messages.h"

#include <boost/asio.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>

#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>

// A scripted player. Every call waits until it is done, and throws if that
// takes too long or fails.
class TestClient
{
public:
	using CloseCode = boost::beast::websocket::close_code;

	// A small receive buffer makes the client fall behind sooner.
	explicit TestClient(std::uint16_t port, std::optional<int> receiveBufferBytes = std::nullopt);

	// Connects and logs in.
	TestClient(std::uint16_t port, const std::string& name);

	void Send(const quiz::protocol::ClientMessage& message);
	void SendText(const std::string& text);
	void SendBinary(const std::string& data);

	// Skips the messages that only say that the server is still there.
	[[nodiscard]] quiz::protocol::ServerMessage Receive();
	[[nodiscard]] quiz::protocol::KeepAlive ReceiveKeepAlive();

	// Waits for the server to close the connection, and returns the reason it
	// gave, or CloseCode::none if it just cut the connection. Throws if a
	// message arrives instead.
	[[nodiscard]] CloseCode WaitForClose();

	// Leaves politely.
	void Close();

	// Vanishes, like a client that crashed.
	void Drop();

private:
	using Handler = std::function<void(boost::system::error_code)>;

	[[nodiscard]] quiz::protocol::ServerMessage ReceiveAny();
	[[nodiscard]] boost::system::error_code Wait(const std::function<void(Handler)>& start);
	void Check(boost::system::error_code error) const;

	boost::asio::io_context m_context;
	boost::beast::websocket::stream<boost::asio::ip::tcp::socket> m_stream{m_context};
	boost::beast::flat_buffer m_buffer;
};
