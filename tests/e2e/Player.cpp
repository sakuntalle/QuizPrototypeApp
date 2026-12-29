#include "Player.h"

#include "DesktopClient.h"
#include "WebClient.h"

#include <QStringList>

#include <stdexcept>

namespace
{
	[[nodiscard]] ClientKind KindOf(const QString& name)
	{
		if (name == "desktop")
		{
			return ClientKind::Desktop;
		}
		if (name == "web" && WebClient::IsAvailable())
		{
			return ClientKind::Web;
		}
		throw std::runtime_error("QUIZ_CLIENTS: there is no client \"" + name.toStdString() + "\" in this build");
	}
}

std::pair<ClientKind, ClientKind> ClientsToTest()
{
	const QStringList names = qEnvironmentVariable("QUIZ_CLIENTS", "desktop").split('-');
	return {KindOf(names.first()), KindOf(names.last())};
}

std::unique_ptr<Player> OpenClient(ClientKind kind, const QString& pageServer)
{
	if (kind == ClientKind::Desktop)
	{
		return std::make_unique<DesktopClient>();
	}
	return std::make_unique<WebClient>(pageServer);
}
