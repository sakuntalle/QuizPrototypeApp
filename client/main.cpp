#ifdef __EMSCRIPTEN__
#include "client/WebPage.h"
#endif

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(QuizPlugin)

int main(int argc, char* argv[])
{
	QGuiApplication app(argc, argv);
	QGuiApplication::setApplicationName("Quiz");

	QQmlApplicationEngine engine;
#ifdef __EMSCRIPTEN__
	engine.setInitialProperties({{"defaultServer", quiz::PageAddress()}});
#endif
	engine.loadFromModule("Quiz", "Main");
	if (engine.rootObjects().isEmpty())
	{
		return 1;
	}
#ifdef __EMSCRIPTEN__
	quiz::KeepAccessiblePositions(*qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst()));
#endif
	return QGuiApplication::exec();
}
