// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtCore/qglobal.h>

QT_BEGIN_NAMESPACE
class QQuickItem;
QT_END_NAMESPACE

namespace Material3 {

// For what moves when a state changes, and nothing an app uses: whether somebody sees the
// change. One that nobody sees, or that makes a row of a list another row, has no way to show.

// Whether the next frame shows the item, wherever it lies. A window that is hidden or covered
// draws none; one that is drawn by a QQuickRenderControl (QQuickWidget) is seen with the window
// around it.
bool isSeen(const QQuickItem *item);

// Whether it is seen and a part of it lies in the window and in every item around it that
// clips: not what is scrolled out of a list
bool isInSight(const QQuickItem *item);

// Connects the slot of the item, given with SLOT(), to the signals pooled() and reused() of the
// delegates it is in, once, however often this is called. A view has made its attached object
// for each of its delegates, the children of its contentItem; the item may be such a delegate
// or deep in one.
void listenToReuse(QQuickItem *item, const char *slot);

} // namespace Material3
