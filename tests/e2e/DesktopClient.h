#pragma once

#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QString>

#include <functional>

// The client's real window, used the way a player does: it finds things by
// the text they show, and clicks and types. Everything waits for a while
// before it fails.
class DesktopClient
{
public:
	DesktopClient();

	void ConnectTo(const QString& address, const QString& name);

	// Replaces what is in the field with this label. Plain letters only.
	void Type(const QString& label, const QString& text);

	// Types without clicking anywhere first.
	void TypeAtOnce(const QString& text);
	void PressEnter();

	void Click(const QString& button);

	// True once a text that contains this is on the screen.
	[[nodiscard]] bool Shows(const QString& text);

	// True if a button with this text can be clicked right now.
	[[nodiscard]] bool CanClick(const QString& button) const;

	void CloseWindow();

	// Saves what the window shows, if QUIZ_SCREENSHOTS names a folder.
	void Screenshot(const QString& name);

private:
	using Condition = std::function<bool(const QQuickItem&)>;

	[[nodiscard]] QQuickItem* Find(const Condition& condition) const;
	[[nodiscard]] QQuickItem& WaitFor(const Condition& condition, const QString& description);
	void ClickOn(const QQuickItem& item);
	void Activate();

	QQmlApplicationEngine m_engine;
	QQuickWindow* m_window = nullptr; // owned by the engine
};
