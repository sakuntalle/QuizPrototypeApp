#include "TestClient.h"

#include <stdexcept>
#include <utility>
#include <variant>

namespace asio = boost::asio;
namespace beast = boost::beast;
using asio::ip::tcp;
using boost::system::error_code;

namespace
{
	constexpr std::chrono::seconds kPatience(5);
}

TestClient::TestClient(std::uint16_t port, std::optional<int> receiveBufferBytes)
{
	if (receiveBufferBytes)
	{
		m_stream.next_layer().open(tcp::v4());
		m_stream.next_layer().set_option(asio::socket_base::receive_buffer_size(*receiveBufferBytes));
	}
	Check(Wait([&](Handler done)
	{
		m_stream.next_layer().async_connect({asio::ip::address_v4::loopback(), port}, std::move(done));
	}));
	Check(Wait([&](Handler done) { m_stream.async_handshake("127.0.0.1", "/", std::move(done)); }));
}

TestClient::TestClient(std::uint16_t port, const std::string& name)
	: TestClient(port)
{
	Send(quiz::protocol::Login{name});
	if (Receive() != quiz::protocol::ServerMessage{quiz::protocol::LoggedIn{}})
	{
		throw std::runtime_error("the login failed");
	}
}

void TestClient::Send(const quiz::protocol::ClientMessage& message)
{
	SendText(quiz::protocol::Serialize(message));
}

void TestClient::SendText(const std::string& text)
{
	m_stream.text(true);
	Check(Wait([&](Handler done)
	{
		m_stream.async_write(asio::buffer(text), [done](error_code error, std::size_t) { done(error); });
	}));
}

void TestClient::SendBinary(const std::string& data)
{
	m_stream.binary(true);
	Check(Wait([&](Handler done)
	{
		m_stream.async_write(asio::buffer(data), [done](error_code error, std::size_t) { done(error); });
	}));
}

quiz::protocol::ServerMessage TestClient::Receive()
{
	for (;;)
	{
		const quiz::protocol::ServerMessage message = ReceiveAny();
		if (!std::holds_alternative<quiz::protocol::KeepAlive>(message))
		{
			return message;
		}
	}
}

quiz::protocol::KeepAlive TestClient::ReceiveKeepAlive()
{
	return std::get<quiz::protocol::KeepAlive>(ReceiveAny());
}

quiz::protocol::ServerMessage TestClient::ReceiveAny()
{
	Check(Wait([&](Handler done)
	{
		m_stream.async_read(m_buffer, [done](error_code error, std::size_t) { done(error); });
	}));
	const std::string text = beast::buffers_to_string(m_buffer.data());
	m_buffer.clear();
	const auto message = quiz::protocol::ParseServerMessage(text);
	if (!message)
	{
		throw std::runtime_error("the server sent something unknown: " + text);
	}
	return *message;
}

TestClient::CloseCode TestClient::WaitForClose()
{
	const error_code error = Wait([&](Handler done)
	{
		m_stream.async_read(m_buffer, [done](error_code error, std::size_t) { done(error); });
	});
	if (!error)
	{
		throw std::runtime_error("expected the connection to close, got " + beast::buffers_to_string(m_buffer.data()));
	}
	// Not decided by the error: the connection may be reset right after the
	// server has given its reason.
	return static_cast<CloseCode>(m_stream.reason().code);
}

void TestClient::Close()
{
	Check(Wait([&](Handler done) { m_stream.async_close(CloseCode::normal, std::move(done)); }));
}

void TestClient::Drop()
{
	// Closing without lingering resets the connection.
	m_stream.next_layer().set_option(asio::socket_base::linger(true, 0));
	m_stream.next_layer().close();
}

error_code TestClient::Wait(const std::function<void(Handler)>& start)
{
	std::optional<error_code> result;
	start([&result](error_code error) { result = error; });
	m_context.restart();
	m_context.run_for(kPatience);
	if (!result)
	{
		// Finish the operation first, because it still uses result.
		m_stream.next_layer().close();
		m_context.run();
		throw std::runtime_error("the server did not respond in time");
	}
	return *result;
}

void TestClient::Check(error_code error) const
{
	if (error)
	{
		throw boost::system::system_error(error);
	}
}
