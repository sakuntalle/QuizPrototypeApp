#include "server/GameServer.h"

#include "protocol/Messages.h"

#include <cstdio>
#include <exception>
#include <format>
#include <memory>
#include <print>
#include <utility>
#include <variant>

namespace asio = boost::asio;
using asio::ip::tcp;

namespace quiz
{
	namespace
	{
		constexpr auto kResult = asio::as_tuple(asio::use_awaitable);
		constexpr std::chrono::milliseconds kAcceptRetryDelay(100);

		// Nothing here should throw, so if it does, don't hide it.
		void Rethrow(std::exception_ptr error)
		{
			if (error)
			{
				std::rethrow_exception(error);
			}
		}
	}

	GameServer::GameServer(asio::any_io_executor executor, GameHub hub, Settings settings)
		: m_executor(std::move(executor))
		, m_hub(std::move(hub))
		, m_settings(std::move(settings))
		, m_acceptor(m_executor)
		, m_keepAliveTimer(m_executor)
	{
	}

	std::expected<std::uint16_t, std::string> GameServer::Start()
	{
		try
		{
			const tcp::endpoint endpoint(m_settings.address, m_settings.port);
			m_acceptor.open(endpoint.protocol());
#ifndef _WIN32
			// Lets the server restart at once. On Windows, this option would
			// let two servers share the port.
			m_acceptor.set_option(tcp::acceptor::reuse_address(true));
#endif
			m_acceptor.bind(endpoint);
			m_acceptor.listen();
			const std::uint16_t port = m_acceptor.local_endpoint().port();
			asio::co_spawn(m_executor, Accept(), Rethrow);
			asio::co_spawn(m_executor, KeepPlayersInformed(), Rethrow);
			return port;
		}
		catch (const boost::system::system_error& error)
		{
			return std::unexpected(std::format("cannot listen on {} port {}: {}",
				m_settings.address.to_string(), m_settings.port, error.code().message()));
		}
	}

	void GameServer::Stop()
	{
		boost::system::error_code ignored;
		m_acceptor.close(ignored);
		m_keepAliveTimer.cancel();
		for (boost::beast::tcp_stream* visitor : m_visitors)
		{
			visitor->close();
		}
		for (Session* session : m_sessions)
		{
			session->Close(Session::CloseCode::going_away, "the server is shutting down");
		}
	}

	asio::awaitable<void> GameServer::Accept()
	{
		for (;;)
		{
			tcp::socket socket(m_executor);
			const auto [error] = co_await m_acceptor.async_accept(socket, kResult);
			if (!m_acceptor.is_open())
			{
				co_return;
			}
			if (error)
			{
				// Such as having too many open connections: wait until some close.
				std::println(stderr, "cannot accept a connection: {}", error.message());
				asio::steady_timer timer(m_executor, kAcceptRetryDelay);
				co_await timer.async_wait(kResult);
				continue;
			}
			asio::co_spawn(m_executor, Serve(std::move(socket)), Rethrow);
		}
	}

	asio::awaitable<void> GameServer::Serve(tcp::socket socket)
	{
		boost::beast::tcp_stream stream(std::move(socket));
		m_visitors.insert(&stream);
		std::optional<WebRequest> request = co_await AnswerWebRequests(stream, m_settings.webFiles, m_settings.timeouts.handshake);
		m_visitors.erase(&stream);
		if (request)
		{
			co_await Play(stream.release_socket(), std::move(*request));
		}
	}

	asio::awaitable<void> GameServer::Play(tcp::socket socket, WebRequest request)
	{
		const auto session = std::make_shared<Session>(std::move(socket), m_settings.timeouts);
		m_sessions.insert(session.get());

		std::optional<PlayerId> player;
		if (co_await session->Open(request))
		{
			asio::steady_timer loginTimer(m_executor, m_settings.loginTimeout);
			loginTimer.async_wait([weak = std::weak_ptr(session)](const boost::system::error_code& error)
			{
				if (const auto waiting = weak.lock(); waiting && !error)
				{
					waiting->Close(Session::CloseCode::policy_error, "no login");
				}
			});

			while (const std::optional<std::string> text = co_await session->Read())
			{
				Handle(*session, player, *text);
				if (player)
				{
					loginTimer.cancel();
				}
			}
		}

		m_sessions.erase(session.get());
		if (player)
		{
			m_players.erase(*player);
			Deliver(m_hub.Leave(*player));
		}
	}

	asio::awaitable<void> GameServer::KeepPlayersInformed()
	{
		const std::string text = protocol::Serialize(protocol::ServerMessage{protocol::KeepAlive{.next = m_settings.keepAlive}});
		for (;;)
		{
			m_keepAliveTimer.expires_after(m_settings.keepAlive);
			co_await m_keepAliveTimer.async_wait(kResult);
			if (!m_acceptor.is_open())
			{
				co_return;
			}
			for (const auto& [player, session] : m_players)
			{
				session->Send(text);
			}
		}
	}

	void GameServer::Handle(Session& session, std::optional<PlayerId>& player, const std::string& text)
	{
		const auto message = protocol::ParseClientMessage(text);
		if (!message)
		{
			Reject(session, message.error());
		}
		else if (const auto* login = std::get_if<protocol::Login>(&*message))
		{
			if (player)
			{
				Reject(session, protocol::ErrorCode::InvalidMessage);
				return;
			}
			const GameHub::JoinResult joined = m_hub.Join(login->name);
			player = joined.player;
			m_players.emplace(joined.player, &session);
			// First, so that the player notices a lost connection from the start.
			session.Send(protocol::Serialize(protocol::ServerMessage{protocol::KeepAlive{.next = m_settings.keepAlive}}));
			Deliver(joined.messages);
		}
		else if (const auto* answer = std::get_if<protocol::Answer>(&*message))
		{
			if (!player)
			{
				Reject(session, protocol::ErrorCode::NotInGame);
				return;
			}
			Deliver(m_hub.Answer(*player, answer->option));
		}
	}

	void GameServer::Reject(Session& session, protocol::ErrorCode code)
	{
		session.Send(protocol::Serialize(protocol::ServerMessage{protocol::Error{.code = code}}));
		// The player can fix the other errors, such as a name that is too long.
		if (code == protocol::ErrorCode::InvalidMessage || code == protocol::ErrorCode::UnsupportedVersion)
		{
			session.Close(Session::CloseCode::policy_error, "message not accepted");
		}
	}

	void GameServer::Deliver(std::span<const Outgoing> messages)
	{
		for (const Outgoing& outgoing : messages)
		{
			if (const auto player = m_players.find(outgoing.to); player != m_players.end())
			{
				player->second->Send(protocol::Serialize(outgoing.message));
			}
		}
	}
}
