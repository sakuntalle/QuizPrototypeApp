#include "client/WebPage.h"

#include <QAccessible>
#include <QHash>
#include <QQuickItem>
#include <QQuickWindow>
#include <QRectF>

#include <emscripten/val.h>

#include <memory>
#include <string>
#include <utility>

namespace quiz
{
	namespace
	{
		using Positions = QHash<const QQuickItem*, QRectF>;

		void ReportMoves(QQuickItem& item, const Positions& before, Positions& now)
		{
			const QRectF position = item.mapRectToScene(QRectF(0, 0, item.width(), item.height()));
			now.insert(&item, position);
			if (before.value(&item) != position && QAccessible::queryAccessibleInterface(&item))
			{
				QAccessibleEvent moved(&item, QAccessible::LocationChanged);
				QAccessible::updateAccessibility(&moved);
			}
			for (QQuickItem* child : item.childItems())
			{
				if (child->isVisible())
				{
					ReportMoves(*child, before, now);
				}
			}
		}
	}

	QString PageHost()
	{
		const auto host = emscripten::val::global("window")["location"]["hostname"].as<std::string>();
		return host.empty() ? "localhost" : QString::fromStdString(host);
	}

	void KeepAccessiblePositions(QQuickWindow& window)
	{
		// After each frame, because items get their final places just before it.
		QObject::connect(&window, &QQuickWindow::frameSwapped, &window,
			[&window, before = std::make_shared<Positions>()]
			{
				if (QAccessible::isActive())
				{
					Positions now;
					ReportMoves(*window.contentItem(), *before, now);
					*before = std::move(now);
				}
			});
	}
}
