#include "server/Session.h"

#include "protocol/Messages.h"

#include <exception>
#include <utility>

namespace asio = boost::asio;
namespace beast = boost::beast;
namespace websocket = beast::websocket;
using asio::ip::tcp;

namespace quiz
{
	namespace
	{
		// Reports errors as values, since a client that leaves is nothing exceptional.
		constexpr auto kResult = asio::as_tuple(asio::use_awaitable);

		// Far more than a game sends. A client this far behind isn't reading.
		constexpr std::size_t kMaxOutgoing = 256;

		// What the system may hold for a client that isn't reading. By default
		// it grows to megabytes, for each connection.
		constexpr int kSendBufferBytes = 32 * 1024;
	}

	Session::Session(tcp::socket socket, const Timeouts& timeouts)
		: m_stream(std::move(socket))
	{
		// Fails if the client has already left, which Open() will notice.
		boost::system::error_code ignored;
		m_stream.next_layer().set_option(tcp::no_delay(true), ignored);
		m_stream.next_layer().set_option(asio::socket_base::send_buffer_size(kSendBufferBytes), ignored);

		m_stream.set_option(websocket::stream_base::timeout{
			.handshake_timeout = timeouts.handshake,
			.idle_timeout = timeouts.idle,
			.keep_alive_pings = true,
		});
		m_stream.read_message_max(protocol::kMaxClientMessageBytes);
	}

	asio::awaitable<bool> Session::Open(const WebRequest& request)
	{
		const auto [error] = co_await m_stream.async_accept(request, kResult);
		co_return !error;
	}

	asio::awaitable<std::optional<std::string>> Session::Read()
	{
		if (m_closeReason)
		{
			co_return std::nullopt;
		}
		const auto [error, size] = co_await m_stream.async_read(m_buffer, kResult);
		if (error || m_closeReason)
		{
			co_return std::nullopt;
		}
		std::string text = m_stream.got_text() ? beast::buffers_to_string(m_buffer.data()) : std::string();
		m_buffer.consume(size);
		co_return text;
	}

	void Session::Send(std::string text)
	{
		if (m_closeReason)
		{
			return;
		}
		if (m_outgoing.size() >= kMaxOutgoing)
		{
			Abort();
			return;
		}
		m_outgoing.push_back(std::move(text));
		StartWriting();
	}

	void Session::Close(CloseCode code, std::string_view reason)
	{
		if (m_closeReason)
		{
			return;
		}
		if (!m_stream.is_open())
		{
			Abort();
			return;
		}
		m_closeReason.emplace(code, reason);
		StartWriting();
	}

	void Session::StartWriting()
	{
		if (m_writing)
		{
			return;
		}
		m_writing = true;
		// The handler keeps this session alive until everything is written.
		asio::co_spawn(m_stream.get_executor(), Write(), [self = shared_from_this()](std::exception_ptr error)
		{
			if (error)
			{
				std::rethrow_exception(error);
			}
		});
	}

	asio::awaitable<void> Session::Write()
	{
		while (!m_outgoing.empty())
		{
			const std::string text = std::move(m_outgoing.front());
			m_outgoing.pop_front();
			const auto [error, size] = co_await m_stream.async_write(asio::buffer(text), kResult);
			if (error)
			{
				Abort();
				break;
			}
		}
		if (m_closeReason)
		{
			co_await m_stream.async_close(*m_closeReason, kResult);
		}
		m_writing = false;
	}

	void Session::Abort()
	{
		m_outgoing.clear();
		boost::system::error_code ignored;
		m_stream.next_layer().close(ignored);
	}
}
