#include <QGuiApplication>

#include <catch2/catch_session.hpp>

namespace
{
	void SetDefault(const char* variable, const char* value)
	{
		if (!qEnvironmentVariableIsSet(variable))
		{
			qputenv(variable, value);
		}
	}
}

int main(int argc, char* argv[])
{
	// Draws into memory, so the tests need no screen and don't open windows.
	SetDefault("QT_QPA_PLATFORM", "offscreen");
	SetDefault("QT_QUICK_BACKEND", "software");

	const QGuiApplication app(argc, argv);
	return Catch::Session().run(argc, argv);
}
