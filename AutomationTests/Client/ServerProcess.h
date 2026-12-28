#pragma once

#include <QProcess>
#include <QString>
#include <QTemporaryDir>

// The real quiz_server program, with a question of its own: "What is 2 + 2?"
// with the answers "three", "four", "five" and "six".
class ServerProcess
{
public:
	ServerProcess();
	~ServerProcess();

	void Start();

	// Lets the server say goodbye. Not on Windows, which has no such signal.
	void Stop();

	// Ends it at once, like a crash.
	void Kill();

	// The same after a restart.
	[[nodiscard]] QString Address() const { return "127.0.0.1:" + m_port; }

private:
	QTemporaryDir m_folder;
	QProcess m_process;
	QString m_port = "0";
};
