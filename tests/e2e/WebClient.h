#pragma once

#include "Player.h"

#include <QJsonObject>
#include <QJsonValue>
#include <QProcess>

// The web client in a real browser, with nothing on the screen. The browser is
// controlled by web/player.mjs, one line of JSON for each request and reply.
//
// QUIZ_BROWSER chooses the browser: "chromium" (the default) and "webkit",
// the engines of Chrome and Safari, are those that Playwright installs, and
// "chrome" is the one already on the computer.
class WebClient : public Player
{
public:
	// Whether this build was given a web client to test.
	[[nodiscard]] static bool IsAvailable();

	explicit WebClient(const QString& pageServer);
	~WebClient() override;

	void Type(const QString& label, const QString& text) override;
	void TypeAtOnce(const QString& text) override;
	void PressEnter() override;
	void Click(const QString& button) override;
	[[nodiscard]] bool Shows(const QString& text, std::chrono::milliseconds patience) override;
	[[nodiscard]] bool CanClick(const QString& button) override;
	void CloseWindow() override;
	void Screenshot(const QString& name) override;

private:
	[[nodiscard]] QJsonValue Ask(const QString& action, QJsonObject request = {}, std::chrono::milliseconds patience = std::chrono::seconds(20));

	QProcess m_browser;
};
