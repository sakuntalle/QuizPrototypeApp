#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(QuizPlugin)

int main(int argc, char* argv[])
{
	QGuiApplication app(argc, argv);
	QGuiApplication::setApplicationName("Quiz");

	QQmlApplicationEngine engine;
	engine.loadFromModule("Quiz", "Main");
	if (engine.rootObjects().isEmpty())
	{
		return 1;
	}
	return QGuiApplication::exec();
}
