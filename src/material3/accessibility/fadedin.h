// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QObject>

namespace Material3 {

// The singleton FadedIn: what a popup of the style tells iOS when its contents have faded in.
// It is the inside of the style and not an interface for apps.
//
// Qt keeps for iOS a list of what assistive technology finds in a window, leaves out what has
// the opacity 0 while it makes the list, and makes it anew only when an item is created, shown,
// hidden or destroyed (Qt 6.11.3: quiview_accessibility.mm, qiosplatformaccessibility.mm). An
// opacity that grows is none of these. So when iOS asked while a menu was fading in, its last
// entries stayed unknown to VoiceOver for as long as it was open. Nothing of this on other
// platforms, where Qt is asked each time.
class FadedIn : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit FadedIn(QObject *parent = nullptr);

    // Says that what is in the item is shown, so that the list is made anew. Nothing without an
    // assistive technology.
    Q_INVOKABLE static void tell(QQuickItem *item);

    // Whether the platform needs it: iOS. Tests set it.
    static bool needed;
};

} // namespace Material3
