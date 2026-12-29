#pragma once

#include <QString>

#include <chrono>
#include <memory>
#include <utility>

// Someone with a client on the screen, used the way a player does: it finds
// things by the text they show, and clicks and types. Everything waits for a
// while before it fails.
class Player
{
public:
	virtual ~Player() = default;

	// Replaces what is in the field with this label.
	virtual void Type(const QString& label, const QString& text) = 0;

	// Types without clicking anywhere first.
	virtual void TypeAtOnce(const QString& text) = 0;
	virtual void PressEnter() = 0;

	virtual void Click(const QString& button) = 0;

	// True once a text that contains this is on the screen.
	[[nodiscard]] virtual bool Shows(const QString& text, std::chrono::milliseconds patience = std::chrono::seconds(5)) = 0;

	// True if a button with this text can be clicked right now.
	[[nodiscard]] virtual bool CanClick(const QString& button) = 0;

	// Closes the window or the browser tab.
	virtual void CloseWindow() = 0;

	// Saves what the client shows, if QUIZ_SCREENSHOTS names a folder.
	virtual void Screenshot(const QString& name) = 0;

	void ConnectTo(const QString& address, const QString& name)
	{
		Type("Your name", name);
		Type("Server", address);
		Click("Connect");
	}
};

enum class ClientKind
{
	Desktop,
	Web
};

// The clients of the first and the second player. ctest runs the same tests with
// different ones, and names them in QUIZ_CLIENTS, such as "desktop-web". Desktop
// clients if that isn't set.
[[nodiscard]] std::pair<ClientKind, ClientKind> ClientsToTest();

// The web client's page comes from this server, or from one just for the page if
// this is empty. The desktop client doesn't need it.
[[nodiscard]] std::unique_ptr<Player> OpenClient(ClientKind kind, const QString& pageServer = {});
