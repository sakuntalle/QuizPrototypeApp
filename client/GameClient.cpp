#include "client/GameClient.h"

#include <QUrl>
#include <QWebSocket>

#include <chrono>
#include <optional>
#include <string>
#include <variant>

namespace quiz
{
	namespace
	{
		constexpr int kDefaultPort = 2016;

		// To connect and log in.
		constexpr std::chrono::seconds kConnectTimeout(10);

		std::optional<QUrl> ToUrl(const QString& address)
		{
			QUrl url("ws://" + address, QUrl::StrictMode);
			const bool onlyHostAndPort = url.path().isEmpty() && url.userInfo().isEmpty() && !url.hasQuery() && !url.hasFragment();
			if (!url.isValid() || url.host().isEmpty() || !onlyHostAndPort)
			{
				return std::nullopt;
			}
			url.setPort(url.port(kDefaultPort));
			return url;
		}

		template <typename Strings>
		QStringList ToStringList(const Strings& strings)
		{
			QStringList list;
			list.reserve(static_cast<qsizetype>(strings.size()));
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
		connect(&m_connectTimer, &QTimer::timeout, this, [this]
		{
			disconnectWith(tr("The server at %1 didn't respond.").arg(m_address));
		});
		connect(&m_silenceTimer, &QTimer::timeout, this, &GameClient::checkConnection);
	}

	void GameClient::connectToServer(const QString& address, const QString& name)
	{
		if (m_state != State::Disconnected)
		{
			return;
		}
		const QByteArray trimmedName = name.trimmed().toUtf8();
		if (trimmedName.isEmpty())
		{
			setProblem(tr("Please enter your name."));
			return;
		}
		if (static_cast<std::size_t>(trimmedName.size()) > protocol::kMaxNameBytes)
		{
			setProblem(tr("This name is too long."));
			return;
		}
		m_address = address.trimmed();
		const std::optional<QUrl> url = ToUrl(m_address);
		if (!url)
		{
			setProblem(tr("The server address doesn't look right. Try something like localhost or 192.168.1.5:2016."));
			return;
		}

		setProblem({});
		setState(State::Connecting);
		m_connectTimer.start(kConnectTimeout);

		m_socket = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
		m_socket->setMaxAllowedIncomingMessageSize(protocol::kMaxServerMessageBytes);
		connect(m_socket, &QWebSocket::connected, this, [this, login = protocol::Login{trimmedName.toStdString()}] { send(login); });
		connect(m_socket, &QWebSocket::textMessageReceived, this, &GameClient::handleText);
		connect(m_socket, &QWebSocket::binaryMessageReceived, this, [this] { handleText({}); });
		connect(m_socket, &QWebSocket::errorOccurred, this, &GameClient::handleLostConnection);
		connect(m_socket, &QWebSocket::disconnected, this, &GameClient::handleLostConnection);
		m_socket->open(*url);
	}

	void GameClient::answer(int option)
	{
		const bool canAnswer = m_state == State::Playing
			&& m_answerState != AnswerState::Checking
			&& m_answerState != AnswerState::Right;
		if (canAnswer && option >= 0 && option < m_options.size())
		{
			setAnswer(AnswerState::Checking, option);
			send(protocol::Answer{static_cast<std::size_t>(option)});
		}
	}

	void GameClient::leave()
	{
		disconnectWith({});
	}

	void GameClient::handleText(const QString& text)
	{
		m_heardFromServer = true;
		const std::string utf8 = text.toStdString();
		if (utf8.size() > protocol::kMaxServerMessageBytes)
		{
			// Only happens in browsers. Elsewhere, the socket sees to it.
			disconnectWith(tr("The connection to the server was lost."));
			return;
		}
		const auto message = protocol::ParseServerMessage(utf8);
		if (!message)
		{
			disconnectWith(tr("The server at %1 isn't a quiz server, or has a different version.").arg(m_address));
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
			setAnswer(message.correct ? AnswerState::Right : AnswerState::Wrong, m_chosenOption);
		}
	}

	void GameClient::handle(const protocol::OpponentLeft& message)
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
				disconnectWith(tr("The server didn't accept this name."));
				break;
			case protocol::ErrorCode::UnsupportedVersion:
				disconnectWith(tr("The server has a different version. Please update the game."));
				break;
			case protocol::ErrorCode::BadMessage:
			case protocol::ErrorCode::NotInGame:
				disconnectWith(tr("Something went wrong. Please connect again."));
				break;
		}
	}

	void GameClient::handleLostConnection()
	{
		if (m_state == State::Connecting)
		{
			disconnectWith(tr("Can't connect to a quiz server at %1.").arg(m_address));
		}
		else if (m_socket->closeCode() == QWebSocketProtocol::CloseCodeGoingAway)
		{
			disconnectWith(tr("The server was shut down."));
		}
		else
		{
			disconnectWith(tr("The connection to the server was lost."));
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

	void GameClient::disconnectWith(const QString& problem)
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
		setProblem(problem);
		setState(State::Disconnected);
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
