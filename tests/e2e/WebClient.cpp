#include "WebClient.h"

#include <QDir>
#include <QJsonDocument>
#include <QProcessEnvironment>
#include <QTest>

#include <stdexcept>
#include <tuple>

bool WebClient::IsAvailable()
{
	return *QUIZ_WEB_CLIENT != '\0';
}

WebClient::WebClient(const QString& pageServer)
{
	QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
	environment.insert("PLAYWRIGHT_BROWSERS_PATH", QUIZ_BROWSERS_DIR);
	m_browser.setProcessEnvironment(environment);
	m_browser.setProcessChannelMode(QProcess::ForwardedErrorChannel);
	m_browser.start(QUIZ_NODE, {QUIZ_WEB_PLAYER, QUIZ_PLAYWRIGHT_DIR "/package", QUIZ_WEB_CLIENT, qEnvironmentVariable("QUIZ_BROWSER", "chromium")});
	std::ignore = Ask("open", {{"pageServer", pageServer}}, std::chrono::seconds(60));
}

WebClient::~WebClient()
{
	// Closes the browser too.
	m_browser.closeWriteChannel();
	if (!m_browser.waitForFinished(10000))
	{
		m_browser.kill();
		m_browser.waitForFinished();
	}
}

void WebClient::Type(const QString& label, const QString& text)
{
	std::ignore = Ask("type", {{"label", label}, {"text", text}});
}

void WebClient::TypeAtOnce(const QString& text)
{
	std::ignore = Ask("typeAtOnce", {{"text", text}});
}

void WebClient::PressEnter()
{
	std::ignore = Ask("pressEnter");
}

void WebClient::Click(const QString& button)
{
	std::ignore = Ask("click", {{"button", button}});
}

bool WebClient::Shows(const QString& text, std::chrono::milliseconds patience)
{
	return Ask("shows", {{"text", text}, {"patience", static_cast<qint64>(patience.count())}}, patience + std::chrono::seconds(20)).toBool();
}

bool WebClient::CanClick(const QString& button)
{
	return Ask("canClick", {{"button", button}}).toBool();
}

void WebClient::CloseWindow()
{
	std::ignore = Ask("close");
}

void WebClient::Screenshot(const QString& name)
{
	const QString folder = qEnvironmentVariable("QUIZ_SCREENSHOTS");
	if (!folder.isEmpty())
	{
		std::ignore = Ask("screenshot", {{"path", QDir(folder).filePath(name + "-web.png")}});
	}
}

QJsonValue WebClient::Ask(const QString& action, QJsonObject request, std::chrono::milliseconds patience)
{
	request["action"] = action;
	m_browser.write(QJsonDocument(request).toJson(QJsonDocument::Compact) + '\n');
	// Keeps the desktop clients in this process running in the meantime.
	const bool finished = QTest::qWaitFor([this]
	{
		return m_browser.canReadLine() || m_browser.state() == QProcess::NotRunning;
	}, QDeadlineTimer(patience));
	if (!finished || !m_browser.canReadLine())
	{
		throw std::runtime_error("the browser doesn't respond to " + action.toStdString() + ": " + m_browser.errorString().toStdString());
	}
	const QJsonObject reply = QJsonDocument::fromJson(m_browser.readLine()).object();
	if (reply.contains("error"))
	{
		throw std::runtime_error("the web client: " + reply["error"].toString().toStdString());
	}
	return reply["value"];
}
