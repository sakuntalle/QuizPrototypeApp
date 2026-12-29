#include "client/GameClient.h"

#include "protocol/StringRange.h"

#include <QUrl>
#include <QWebSocket>

#include <chrono>
#include <string>
#include <variant>

namespace quiz
{
	namespace
	{
		// To connect and log in.
		constexpr std::chrono::seconds kConnectTimeout(10);

		// These return a message for the player if the text can't be used.

		[[nodiscard]] std::expected<protocol::Login, QString> ToLogin(const QString& name)
		{
			const QByteArray trimmed = name.trimmed().toUtf8();
			if (trimmed.isEmpty())
			{
				return std::unexpected(GameClient::tr("Please enter your name."));
			}
			if (static_cast<std::size_t>(trimmed.size()) > protocol::kMaxNameBytes)
			{
				return std::unexpected(GameClient::tr("This name is too long."));
			}
			return protocol::Login{.name = trimmed.toStdString()};
		}

		[[nodiscard]] std::expected<QUrl, QString> ToUrl(const QString& address)
		{
			QUrl url("ws://" + address, QUrl::StrictMode);
			const bool onlyHostAndPort = url.path().isEmpty() && url.userInfo().isEmpty() && !url.hasQuery() && !url.hasFragment();
			if (!url.isValid() || url.host().isEmpty() || !onlyHostAndPort)
			{
				return std::unexpected(GameClient::tr(
					"The server address doesn't look right. Try something like localhost or 192.168.1.5:2016."));
			}
			url.setPort(url.port(protocol::kDefaultPort));
			return url;
		}

		[[nodiscard]] QStringList ToStringList(const StringRange auto& strings)
		{
			QStringList list;
			list.reserve(static_cast<qsizetype>(std::ranges::size(strings)));
			for (const std::string& text : strings)
			{
				list.append(QString::fromStdString(text));
			}
			return list;
		}
	}

	GameClient::GameClient(QObject* parent)
		: QObject(parent)
	{
		m_connectTimer.setSingleShot(true);
		connect(&m_connectTimer, &QTimer::timeout, this, [this] { disconnectWith(DisconnectReason::NoResponse); });
		connect(&m_silenceTimer, &QTimer::timeout, this, &GameClient::checkConnection);
	}

	void GameClient::connectToServer(const QString& address, const QString& name)
	{
		if (m_state != State::Disconnected)
		{
			return;
		}
		if (const auto started = startConnecting(address, name); !started)
		{
			setProblem(started.error());
		}
	}

	std::expected<void, QString> GameClient::startConnecting(const QString& address, const QString& name)
	{
		const auto login = ToLogin(name);
		if (!login)
		{
			return std::unexpected(login.error());
		}
		const auto url = ToUrl(address.trimmed());
		if (!url)
		{
			return std::unexpected(url.error());
		}

		m_address = address.trimmed();
		setProblem({});
		setState(State::Connecting);
		m_connectTimer.start(kConnectTimeout);

		m_socket = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
		m_socket->setMaxAllowedIncomingMessageSize(protocol::kMaxServerMessageBytes);
		connect(m_socket, &QWebSocket::connected, this, [this, login = *login] { send(login); });
		connect(m_socket, &QWebSocket::textMessageReceived, this, &GameClient::handleText);
		connect(m_socket, &QWebSocket::binaryMessageReceived, this, [this] { handleText({}); });
		connect(m_socket, &QWebSocket::errorOccurred, this, &GameClient::handleLostConnection);
		connect(m_socket, &QWebSocket::disconnected, this, &GameClient::handleLostConnection);
		m_socket->open(*url);
		return {};
	}

	void GameClient::answer(int option)
	{
		const bool canAnswer = m_state == State::Playing
			&& m_answerState != AnswerState::Checking
			&& m_answerState != AnswerState::Correct;
		if (canAnswer && option >= 0 && option < m_options.size())
		{
			setAnswer(AnswerState::Checking, option);
			send(protocol::Answer{.option = static_cast<std::size_t>(option)});
		}
	}

	void GameClient::leave()
	{
		disconnectWith(DisconnectReason::PlayerForfeit);
	}

	void GameClient::handleText(const QString& text)
	{
		m_heardFromServer = true;
		const std::string utf8 = text.toStdString();
		if (utf8.size() > protocol::kMaxServerMessageBytes)
		{
			// Only happens in browsers. Elsewhere, the socket sees to it.
			disconnectWith(DisconnectReason::ConnectionLost);
			return;
		}
		const auto message = protocol::ParseServerMessage(utf8);
		if (!message)
		{
			disconnectWith(DisconnectReason::NotAQuizServer);
			return;
		}
		std::visit([this](const auto& known) { handle(known); }, *message);
	}

	void GameClient::handle(const protocol::LoggedIn&)
	{
		if (m_state != State::Connecting)
		{
			return;
		}
		m_connectTimer.stop();
		setState(State::Waiting);
	}

	void GameClient::handle(const protocol::GameStarted& message)
	{
		if (m_state != State::Waiting && m_state != State::Playing)
		{
			return;
		}
		m_question = QString::fromStdString(message.question);
		m_options = ToStringList(message.options);
		m_opponents = ToStringList(message.opponents);
		m_leftOpponents.clear();
		emit gameChanged();
		setAnswer(AnswerState::None, -1);
		setState(State::Playing);
	}

	void GameClient::handle(const protocol::AnswerChecked& message)
	{
		if (m_answerState == AnswerState::Checking)
		{
			setAnswer(message.correct ? AnswerState::Correct : AnswerState::Incorrect, m_chosenOption);
		}
	}

	void GameClient::handle(const protocol::OpponentForfeit& message)
	{
		const QString name = QString::fromStdString(message.name);
		if (m_opponents.removeOne(name))
		{
			m_leftOpponents.append(name);
			emit gameChanged();
		}
	}

	void GameClient::handle(const protocol::KeepAlive& message)
	{
		// Long enough for one to be late.
		const std::chrono::milliseconds patience = 2 * message.next;
		if (!m_silenceTimer.isActive() || m_silenceTimer.intervalAsDuration() != patience)
		{
			m_silenceTimer.start(patience);
		}
	}

	void GameClient::handle(const protocol::Error& message)
	{
		switch (message.code)
		{
			case protocol::ErrorCode::BadName:
				disconnectWith(DisconnectReason::NameRefused);
				break;
			case protocol::ErrorCode::UnsupportedVersion:
				disconnectWith(DisconnectReason::DifferentVersion);
				break;
			case protocol::ErrorCode::InvalidMessage:
			case protocol::ErrorCode::NotInGame:
				disconnectWith(DisconnectReason::MessageRefused);
				break;
		}
	}

	void GameClient::handleLostConnection()
	{
		if (m_state == State::Connecting)
		{
			disconnectWith(DisconnectReason::CannotConnect);
		}
		else if (m_socket->closeCode() == QWebSocketProtocol::CloseCodeGoingAway)
		{
			disconnectWith(DisconnectReason::ServerStopped);
		}
		else
		{
			disconnectWith(DisconnectReason::ConnectionLost);
		}
	}

	void GameClient::checkConnection()
	{
		if (!m_heardFromServer)
		{
			handleLostConnection();
			return;
		}
		m_heardFromServer = false;
	}

	void GameClient::send(const protocol::ClientMessage& message)
	{
		m_socket->sendTextMessage(QString::fromStdString(protocol::Serialize(message)));
	}

	void GameClient::disconnectWith(DisconnectReason reason)
	{
		m_connectTimer.stop();
		m_silenceTimer.stop();
		if (m_socket)
		{
			// Nothing that this connection still does matters any more.
			m_socket->disconnect(this);
			if (m_socket->state() == QAbstractSocket::ConnectedState)
			{
				m_socket->close();
			}
			else
			{
				m_socket->abort();
			}
			// Not deleted at once, because this may be called by one of its signals.
			m_socket->deleteLater();
			m_socket = nullptr;
		}
		setProblem(describe(reason));
		setState(State::Disconnected);
	}

	QString GameClient::describe(DisconnectReason reason) const
	{
		switch (reason)
		{
			case DisconnectReason::PlayerForfeit:
				return {};
			case DisconnectReason::NoResponse:
				return tr("The server at %1 didn't respond.").arg(m_address);
			case DisconnectReason::CannotConnect:
				return tr("Can't connect to a quiz server at %1.").arg(m_address);
			case DisconnectReason::ConnectionLost:
				return tr("The connection to the server was lost.");
			case DisconnectReason::ServerStopped:
				return tr("The server was shut down.");
			case DisconnectReason::NotAQuizServer:
				return tr("The server at %1 isn't a quiz server, or has a different version.").arg(m_address);
			case DisconnectReason::NameRefused:
				return tr("The server didn't accept this name.");
			case DisconnectReason::DifferentVersion:
				return tr("The server has a different version. Please update the game.");
			case DisconnectReason::MessageRefused:
				return tr("Something went wrong. Please connect again.");
		}
		return {};
	}

	void GameClient::setState(State state)
	{
		if (m_state != state)
		{
			m_state = state;
			emit stateChanged();
		}
	}

	void GameClient::setProblem(const QString& problem)
	{
		if (m_problem != problem)
		{
			m_problem = problem;
			emit problemChanged();
		}
	}

	void GameClient::setAnswer(AnswerState state, int option)
	{
		if (m_answerState != state || m_chosenOption != option)
		{
			m_answerState = state;
			m_chosenOption = option;
			emit answerChanged();
		}
	}
}
