#pragma once

#include "protocol/Messages.h"

#include <QHostAddress>
#include <QList>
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
		// Listens to clients at once: their first message may arrive before a
		// test calls Accept().
		QObject::connect(&m_server, &QWebSocketServer::newConnection, &m_server, [this]
		{
			QWebSocket* const socket = m_server.nextPendingConnection();
			socket->setParent(&m_server); // or nobody would delete it
			QObject::connect(socket, &QWebSocket::textMessageReceived, &m_server, [this](const QString& text) { m_received.append(text); });
			m_waiting.append(socket);
		});
	}

	[[nodiscard]] QString Address() const { return QString("127.0.0.1:%1").arg(m_server.serverPort()); }

	// Waits for a client, and returns its connection.
	[[nodiscard]] QWebSocket& Accept()
	{
		if (!QTest::qWaitFor([this] { return !m_waiting.isEmpty(); }))
		{
			throw std::runtime_error("no client connected");
		}
		return *m_waiting.takeFirst();
	}

	// Waits for the next message of a client.
	[[nodiscard]] std::optional<quiz::protocol::ClientMessage> Receive()
	{
		if (!QTest::qWaitFor([this] { return !m_received.isEmpty(); }))
		{
			return std::nullopt;
		}
		const auto message = quiz::protocol::ParseClientMessage(m_received.takeFirst().toStdString());
		return message ? std::optional(*message) : std::nullopt;
	}

	[[nodiscard]] bool HasNoClient() const { return m_waiting.isEmpty(); }
	[[nodiscard]] bool HasReceivedNothingMore() const { return m_received.isEmpty(); }

	static void Send(QWebSocket& socket, const quiz::protocol::ServerMessage& message)
	{
		socket.sendTextMessage(QString::fromStdString(quiz::protocol::Serialize(message)));
	}

private:
	QStringList m_received;
	QList<QWebSocket*> m_waiting; // owned by m_server
	QWebSocketServer m_server{"fake", QWebSocketServer::NonSecureMode};
};
