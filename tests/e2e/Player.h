#pragma once

#include <QString>

#include <chrono>
#include <memory>
#include <string>
#include <vector>

// Someone with a client on the screen, used the way a player does: it finds
// things by the text they show, and clicks and types. Everything waits for a
// while before it fails.
class Player
{
public:
	virtual ~Player() = default;

	// Replaces what is in the field with this label. Plain letters only.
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

// The kinds to test: the web client only if this build was given one.
[[nodiscard]] std::vector<ClientKind> ClientKinds();

[[nodiscard]] std::string NameOf(ClientKind kind);

[[nodiscard]] std::unique_ptr<Player> OpenClient(ClientKind kind);
