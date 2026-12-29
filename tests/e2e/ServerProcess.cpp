#include "ServerProcess.h"

#include <QFile>
#include <QRegularExpression>
#include <QTest>

#include <stdexcept>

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
		"--port", m_port,
		"--database", m_folder.filePath("quiz.db"),
		"--import-questions", m_folder.filePath("questions.txt"),
	};
	if (*QUIZ_WEB_CLIENT != '\0')
	{
		arguments << "--web-client" << QUIZ_WEB_CLIENT;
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
