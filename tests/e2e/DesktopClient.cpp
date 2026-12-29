#include "DesktopClient.h"

#include <QDir>
#include <QImage>
#include <QTest>
#include <QtQuickTest/quicktest.h>
#include <QtQml/qqmlextensionplugin.h>

#include <stdexcept>

Q_IMPORT_QML_PLUGIN(QuizPlugin)

namespace
{
	[[nodiscard]] QQuickItem* FindIn(QQuickItem* parent, const std::function<bool(const QQuickItem&)>& condition)
	{
		// isVisible() is false for everything on a hidden page.
		if (!parent->isVisible() || parent->opacity() == 0)
		{
			return nullptr;
		}
		if (condition(*parent))
		{
			return parent;
		}
		for (QQuickItem* child : parent->childItems())
		{
			if (QQuickItem* found = FindIn(child, condition))
			{
				return found;
			}
		}
		return nullptr;
	}

	[[nodiscard]] bool IsButton(const QQuickItem& item, const QString& text)
	{
		return item.inherits("QQuickAbstractButton") && item.property("text").toString() == text;
	}
}

DesktopClient::DesktopClient()
{
	m_engine.loadFromModule("Quiz", "Main");
	if (m_engine.rootObjects().isEmpty())
	{
		throw std::runtime_error("the client's window can't be loaded");
	}
	m_window = qobject_cast<QQuickWindow*>(m_engine.rootObjects().constFirst());
	if (!m_window || !QTest::qWaitForWindowExposed(m_window))
	{
		throw std::runtime_error("the client's window doesn't open");
	}
}

void DesktopClient::Type(const QString& label, const QString& text)
{
	const QQuickItem& field = WaitFor([&](const QQuickItem& item)
	{
		return item.inherits("QQuickTextInput") && item.parentItem()->property("label").toString() == label;
	}, "the field " + label);
	Activate();
	ClickOn(field);
	QTest::keySequence(m_window, QKeySequence::SelectAll);
	QTest::keyClick(m_window, Qt::Key_Backspace);
	TypeAtOnce(text);
	if (field.property("text").toString() != text)
	{
		throw std::runtime_error("typing into " + label.toStdString() + " doesn't work");
	}
}

void DesktopClient::TypeAtOnce(const QString& text)
{
	Activate();
	for (const QChar character : text)
	{
		// Any letter, also those that have no key of their own.
		QTest::sendKeyEvent(QTest::Click, m_window, Qt::Key_unknown, QString(character), Qt::NoModifier);
	}
}

void DesktopClient::PressEnter()
{
	Activate();
	QTest::keyClick(m_window, Qt::Key_Return);
}

void DesktopClient::Click(const QString& button)
{
	ClickOn(WaitFor([&](const QQuickItem& item) { return IsButton(item, button) && item.isEnabled(); }, "the button " + button));
}

bool DesktopClient::Shows(const QString& text, std::chrono::milliseconds patience)
{
	return QTest::qWaitFor([&]
	{
		return Find([&](const QQuickItem& item) { return item.property("text").toString().contains(text); }) != nullptr;
	}, QDeadlineTimer(patience));
}

bool DesktopClient::CanClick(const QString& button)
{
	return Find([&](const QQuickItem& item) { return IsButton(item, button) && item.isEnabled(); }) != nullptr;
}

void DesktopClient::CloseWindow()
{
	m_window->close();
	// As when the app quits, everything in the window goes too.
	delete m_window;
	m_window = nullptr;
}

void DesktopClient::Screenshot(const QString& name)
{
	const QString folder = qEnvironmentVariable("QUIZ_SCREENSHOTS");
	if (!folder.isEmpty())
	{
		QTest::qWait(100);
		m_window->grabWindow().save(QDir(folder).filePath(name + "-desktop.png"));
	}
}

QQuickItem* DesktopClient::Find(const Condition& condition) const
{
	return FindIn(m_window->contentItem(), condition);
}

QQuickItem& DesktopClient::WaitFor(const Condition& condition, const QString& description)
{
	QQuickItem* found = nullptr;
	// New items get their place just before they are first drawn. Until then, a
	// click would miss them.
	if (!QTest::qWaitFor([&] { return !QQuickTest::qIsPolishScheduled(m_window) && (found = Find(condition)) != nullptr; }))
	{
		throw std::runtime_error("the client doesn't show " + description.toStdString());
	}
	return *found;
}

void DesktopClient::ClickOn(const QQuickItem& item)
{
	const QPointF center = item.mapToScene(QPointF(item.width() / 2, item.height() / 2));
	QTest::mouseClick(m_window, Qt::LeftButton, {}, center.toPoint());
}

void DesktopClient::Activate()
{
	// Only the active window gets the keys.
	m_window->requestActivate();
	if (!QTest::qWaitForWindowActive(m_window))
	{
		throw std::runtime_error("the client's window doesn't become active");
	}
}
