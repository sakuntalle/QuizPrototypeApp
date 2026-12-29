#pragma once

#include "core/GameHub.h"
#include "server/GameServer.h"

#include <boost/asio.hpp>

#include <cstddef>
#include <cstdint>
#include <thread>

inline const quiz::Question kQuestion{.text = "What is 2 + 2?", .options = {"3", "4", "5", "6"}, .correctOption = 1};

// A server on its own thread and a free port, until the end of the test.
class RunningServer
{
public:
	explicit RunningServer(quiz::GameServer::Settings settings = {}, std::size_t playersPerLobby = 2)
		: m_server(m_context.get_executor(),
			quiz::GameHub::Create({kQuestion}, {.playersPerLobby = playersPerLobby, .seed = 2016}).value(),
			OnAnyPort(settings))
		, m_port(m_server.Start().value())
		, m_thread([this] { m_context.run(); })
	{
	}

	~RunningServer()
	{
		Stop();
	}

	// Returns when every connection has ended.
	void Stop()
	{
		if (m_thread.joinable())
		{
			boost::asio::post(m_context, [this] { m_server.Stop(); });
			m_thread.join();
		}
	}

	// Without waiting, for tests that look at what clients are told.
	void BeginStop()
	{
		boost::asio::post(m_context, [this] { m_server.Stop(); });
	}

	[[nodiscard]] std::uint16_t Port() const { return m_port; }

private:
	[[nodiscard]] static quiz::GameServer::Settings OnAnyPort(quiz::GameServer::Settings settings)
	{
		settings.port = 0;
		return settings;
	}

	boost::asio::io_context m_context;
	quiz::GameServer m_server;
	std::uint16_t m_port;
	std::thread m_thread;
};
