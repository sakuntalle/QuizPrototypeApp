#include <QGuiApplication>

#include <catch2/catch_session.hpp>

#ifdef _MSC_VER
#include <crtdbg.h>
#include <cstdlib>
#endif

namespace
{
	void SetDefault(const char* variable, const char* value)
	{
		if (!qEnvironmentVariableIsSet(variable))
		{
			qputenv(variable, value);
		}
	}

	// On Windows a debug build reports fatal errors in a window and waits for
	// somebody to close it. Nobody sees that window in an automated run, so
	// print the error and end the program instead.
	void PrintFatalErrors()
	{
#ifdef _MSC_VER
		for ([[maybe_unused]] const int type : { _CRT_WARN, _CRT_ERROR, _CRT_ASSERT })
		{
			_CrtSetReportMode(type, _CRTDBG_MODE_FILE);
			_CrtSetReportFile(type, _CRTDBG_FILE_STDERR);
		}
		_set_error_mode(_OUT_TO_STDERR);
		_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
	}
}

int main(int argc, char* argv[])
{
	PrintFatalErrors();

	// Draws into memory, so the tests need no screen and don't open windows.
	SetDefault("QT_QPA_PLATFORM", "offscreen");
	SetDefault("QT_QUICK_BACKEND", "software");

	const QGuiApplication app(argc, argv);
	return Catch::Session().run(argc, argv);
}
