#include "Player.h"

#include "DesktopClient.h"
#include "WebClient.h"

std::vector<ClientKind> ClientKinds()
{
	if (WebClient::IsAvailable())
	{
		return {ClientKind::Desktop, ClientKind::Web};
	}
	return {ClientKind::Desktop};
}

std::string NameOf(ClientKind kind)
{
	return kind == ClientKind::Desktop ? "Desktop" : "Web";
}

std::unique_ptr<Player> OpenClient(ClientKind kind)
{
	if (kind == ClientKind::Desktop)
	{
		return std::make_unique<DesktopClient>();
	}
	return std::make_unique<WebClient>();
}
