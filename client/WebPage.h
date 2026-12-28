#pragma once

#include <QString>

class QQuickWindow;

// What the client needs from the web page it runs in.
namespace quiz
{
	// The host the page came from, which most likely runs the game server too.
	QString PageHost();

	// Tells the browser where buttons and texts are after they have moved, for
	// screen readers that find them by touch. Qt only does this for items that
	// move on their own, not along with what they are in.
	void KeepAccessiblePositions(QQuickWindow& window);
}
