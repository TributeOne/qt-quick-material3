// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtCore/QObject>
#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>

namespace Gallery {

// The opening through which the gallery's pages can scroll with another scroller than
// Qt Quick's Flickable. The build selects one of two sources for it (CMakeLists.txt,
// MATERIAL3_GALLERY_NATIVEEXTRAS; docs/decisions/0020):
//
// - galleryscrollers_plain.cpp, the default: does nothing. Every page scrolls with its
//   Flickable, as without this type.
// - galleryscrollers_nativeextras.cpp: gives every Flickable it finds, but a menu's list
//   (decision 0020), the PlatformScroller of the project qt-native-extras, which scrolls
//   with the original's scroll physics.
//
// Main.qml and GalleryRoute.qml call attach() in both builds, so the gallery's QML imports nothing of another
// project and qmllint sees one API.
class GalleryScrollers : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit GalleryScrollers(QObject *parent = nullptr);

    // What has to be set before the application object exists. Call it first in main().
    static void prepareApplication();

    // Gives the Flickables under root a scroller of their own, once each. Called for the
    // open page and for the window's overlay, whose popups it then follows as they open.
    Q_INVOKABLE void attach(QQuickItem *root);
};

} // namespace Gallery
