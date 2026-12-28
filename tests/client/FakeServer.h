#pragma once

#include "protocol/Messages.h"

#include <QHostAddress>
#include <QStringList>
#include <QTest>
#include <QWebSocket>
#include <QWebSocketServer>

#include <optional>
#include <stdexcept>

// A server that does only what a test tells it to.
class FakeServer
{
public:
	FakeServer()
	{
		if (!m_server.listen(QHostAddress::LocalHost))
		{
			throw std::runtime_error("the fake server can't listen");
		}
	}

	[[nodiscard]] QString Address() const { return QString("127.0.0.1:%1").arg(m_server.serverPort()); }

	// Waits for a client, and returns its connection.
	QWebSocket& Accept()
	{
		if (!QTest::qWaitFor([this] { return m_server.hasPendingConnections(); }))
		{
			throw std::runtime_error("no client connected");
		}
		QWebSocket* const socket = m_server.nextPendingConnection();
		socket->setParent(&m_server); // or nobody would delete it
		QObject::connect(socket, &QWebSocket::textMessageReceived, &m_server, [this](const QString& text) { m_received.append(text); });
		return *socket;
	}

	// Waits for the next message of a client.
	std::optional<quiz::protocol::ClientMessage> Receive()
	{
		if (!QTest::qWaitFor([this] { return !m_received.isEmpty(); }))
		{
			return std::nullopt;
		}
		const auto message = quiz::protocol::ParseClientMessage(m_received.takeFirst().toStdString());
		return message ? std::optional(*message) : std::nullopt;
	}

	[[nodiscard]] bool HasReceivedNothingMore() const { return m_received.isEmpty(); }

	static void Send(QWebSocket& socket, const quiz::protocol::ServerMessage& message)
	{
		socket.sendTextMessage(QString::fromStdString(quiz::protocol::Serialize(message)));
	}

private:
	QStringList m_received;
	QWebSocketServer m_server{"fake", QWebSocketServer::NonSecureMode};
};
