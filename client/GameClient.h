#pragma once

#include "protocol/Messages.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <chrono>

class QWebSocket;

namespace quiz
{
	// The player's side of the game: connects to a server and keeps what the
	// screens show. Knows nothing about how they look.
	class GameClient : public QObject
	{
		Q_OBJECT
		QML_ELEMENT

		Q_PROPERTY(State state READ state NOTIFY stateChanged)
		Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)
		Q_PROPERTY(QString question READ question NOTIFY gameChanged)
		Q_PROPERTY(QStringList options READ options NOTIFY gameChanged)
		Q_PROPERTY(QStringList opponents READ opponents NOTIFY gameChanged)
		Q_PROPERTY(QStringList leftOpponents READ leftOpponents NOTIFY gameChanged)
		Q_PROPERTY(AnswerState answerState READ answerState NOTIFY answerChanged)
		Q_PROPERTY(int chosenOption READ chosenOption NOTIFY answerChanged)

	public:
		enum class State
		{
			Disconnected,
			Connecting,
			Waiting, // for opponents
			Playing
		};
		Q_ENUM(State)

		enum class AnswerState
		{
			None,
			Checking,
			Right,
			Wrong
		};
		Q_ENUM(AnswerState)

		struct Timeouts
		{
			// To connect and log in.
			std::chrono::milliseconds connect = std::chrono::seconds(10);
			// Between checks that the server is still there.
			std::chrono::milliseconds ping = std::chrono::seconds(15);
		};

		explicit GameClient(QObject* parent = nullptr);

		// For the next connection.
		void setTimeouts(const Timeouts& timeouts) { m_timeouts = timeouts; }

		State state() const { return m_state; }

		// Why there is no connection, as a message for the player. Empty if
		// nothing went wrong.
		QString problem() const { return m_problem; }

		QString question() const { return m_question; }
		QStringList options() const { return m_options; }

		// Those still in the game, and those who have left it.
		QStringList opponents() const { return m_opponents; }
		QStringList leftOpponents() const { return m_leftOpponents; }

		AnswerState answerState() const { return m_answerState; }
		// The option answered last, or -1.
		int chosenOption() const { return m_chosenOption; }

		// The address is a host name or IP address, with a port if it isn't the
		// usual one: "localhost", "192.168.1.5:2016", "[::1]:2016".
		Q_INVOKABLE void connectToServer(const QString& address, const QString& name);
		Q_INVOKABLE void answer(int option);
		Q_INVOKABLE void leave();

	signals:
		void stateChanged();
		void problemChanged();
		void gameChanged();
		void answerChanged();

	private:
		void handleText(const QString& text);
		void handle(const protocol::LoggedIn& message);
		void handle(const protocol::GameStarted& message);
		void handle(const protocol::AnswerChecked& message);
		void handle(const protocol::OpponentLeft& message);
		void handle(const protocol::Error& message);

		void handleLostConnection();
		void checkConnection();

		void send(const protocol::ClientMessage& message);
		void disconnectWith(const QString& problem);

		void setState(State state);
		void setProblem(const QString& problem);
		void setAnswer(AnswerState state, int option);

		Timeouts m_timeouts;
		QTimer m_connectTimer;
		QTimer m_pingTimer;
		bool m_heardFromServer = false;

		// Set while there is a connection. Owned by this object, as its parent.
		QWebSocket* m_socket = nullptr;

		State m_state = State::Disconnected;
		QString m_address;
		QString m_problem;
		QString m_question;
		QStringList m_options;
		QStringList m_opponents;
		QStringList m_leftOpponents;
		AnswerState m_answerState = AnswerState::None;
		int m_chosenOption = -1;
	};
}
