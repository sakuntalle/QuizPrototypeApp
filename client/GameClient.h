#pragma once

#include "protocol/Messages.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <expected>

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
			Correct,
			Incorrect
		};
		Q_ENUM(AnswerState)

		explicit GameClient(QObject* parent = nullptr);

		[[nodiscard]] State state() const { return m_state; }

		// Why there is no connection, as a message for the player. Empty if
		// nothing went wrong.
		[[nodiscard]] QString problem() const { return m_problem; }

		[[nodiscard]] QString question() const { return m_question; }
		[[nodiscard]] QStringList options() const { return m_options; }

		// Those still in the game, and those who have left it.
		[[nodiscard]] QStringList opponents() const { return m_opponents; }
		[[nodiscard]] QStringList leftOpponents() const { return m_leftOpponents; }

		[[nodiscard]] AnswerState answerState() const { return m_answerState; }
		// The option answered last, or -1.
		[[nodiscard]] int chosenOption() const { return m_chosenOption; }

		// If this can't work, says why in problem, where the screens find it.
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
		// Why a connection ended, or was never made.
		enum class DisconnectReason
		{
			PlayerForfeit,
			NoResponse,
			CannotConnect,
			ConnectionLost,
			ServerStopped,
			NotAQuizServer,
			NameRefused,
			DifferentVersion,
			MessageRefused
		};

		// Returns what is wrong with the address or the name, for the player.
		[[nodiscard]] std::expected<void, QString> startConnecting(const QString& address, const QString& name);

		void handleText(const QString& text);
		void handle(const protocol::LoggedIn& message);
		void handle(const protocol::GameStarted& message);
		void handle(const protocol::AnswerChecked& message);
		void handle(const protocol::OpponentForfeit& message);
		void handle(const protocol::KeepAlive& message);
		void handle(const protocol::Error& message);

		void handleLostConnection();
		void checkConnection();

		void send(const protocol::ClientMessage& message);
		void disconnectWith(DisconnectReason reason);
		// For the player. Empty if they left themselves, as they know that.
		[[nodiscard]] QString describe(DisconnectReason reason) const;

		void setState(State state);
		void setProblem(const QString& problem);
		void setAnswer(AnswerState state, int option);

		QTimer m_connectTimer;
		QTimer m_silenceTimer;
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
