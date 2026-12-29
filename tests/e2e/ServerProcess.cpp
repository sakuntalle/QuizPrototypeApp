#include "ServerProcess.h"

#include "server/Options.h"

#include <QFile>
#include <QRegularExpression>
#include <QTest>

#include <stdexcept>

namespace
{
	[[nodiscard]] QString Name(std::string_view option)
	{
		return QString::fromUtf8(option.data(), static_cast<qsizetype>(option.size()));
	}
}

ServerProcess::ServerProcess()
{
	QFile questions(m_folder.filePath("questions.txt"));
	if (!questions.open(QFile::WriteOnly) || questions.write("What is 2 + 2?,three,four,five,six,1\n") < 0)
	{
		throw std::runtime_error("cannot write the questions");
	}
	questions.close();
	Start();
}

ServerProcess::~ServerProcess()
{
	Kill();
}

void ServerProcess::Start()
{
	m_process.setProcessChannelMode(QProcess::MergedChannels);
	QStringList arguments = {
		Name(quiz::Options::kPort), m_port,
		Name(quiz::Options::kDatabase), m_folder.filePath("quiz.db"),
		Name(quiz::Options::kImportQuestions), m_folder.filePath("questions.txt"),
	};
	if (const QString webClient = QUIZ_WEB_CLIENT; !webClient.isEmpty())
	{
		arguments << Name(quiz::Options::kWebClient) << webClient;
	}
	m_process.start(QUIZ_SERVER_PROGRAM, arguments);

	static const QRegularExpression listening("listening on \\S+ port (\\d+)");
	QString output;
	while (m_process.waitForReadyRead(5000))
	{
		output += QString::fromUtf8(m_process.readAll());
		if (const auto match = listening.match(output); match.hasMatch())
		{
			m_port = match.captured(1);
			return;
		}
	}
	throw std::runtime_error("the server didn't start: " + output.toStdString());
}

void ServerProcess::Stop()
{
	m_process.terminate();
	// Keeps the clients in this process running, so they can say goodbye too.
	if (!QTest::qWaitFor([this] { return m_process.state() == QProcess::NotRunning; }))
	{
		throw std::runtime_error("the server didn't stop");
	}
}

void ServerProcess::Kill()
{
	m_process.kill();
	m_process.waitForFinished();
}
