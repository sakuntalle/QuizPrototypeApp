#pragma once

#include "Player.h"

#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>

#include <functional>

// The desktop client's real window, inside this process.
class DesktopClient : public Player
{
public:
	DesktopClient();

	void Type(const QString& label, const QString& text) override;
	void TypeAtOnce(const QString& text) override;
	void PressEnter() override;
	void Click(const QString& button) override;
	[[nodiscard]] bool Shows(const QString& text, std::chrono::milliseconds patience) override;
	[[nodiscard]] bool CanClick(const QString& button) override;
	void CloseWindow() override;
	void Screenshot(const QString& name) override;

private:
	using Condition = std::function<bool(const QQuickItem&)>;

	[[nodiscard]] QQuickItem* Find(const Condition& condition) const;
	[[nodiscard]] QQuickItem& WaitFor(const Condition& condition, const QString& description);
	void ClickOn(const QQuickItem& item);
	void Activate();

	QQmlApplicationEngine m_engine;
	QQuickWindow* m_window = nullptr; // owned by the engine
};
