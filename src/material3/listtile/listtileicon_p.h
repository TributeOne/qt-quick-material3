// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the icon theme that its ListTile puts around its
// widgets (list_tile.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtGui/QColor>
#include <QtQuick/QQuickItem>

namespace Material3 {

// Gives an Icon in a tile the color of the tile's icons, whatever color the app gave it. Not for
// apps; made by ListTileTexts for an Icon only.
//
// The color is written past QML, which leaves the Icon's own binding in place: when that has its
// turn, after a change of the theme for example, the tile's color is written again, and what the
// binding wanted is kept for the time after the tile. So it is with a color that an app sets while
// the Icon is in the tile: it shows only after the tile. The tile's iconColor is the one to set.
class ListTileIcon : public QObject
{
    Q_OBJECT

public:
    ListTileIcon(QQuickItem *icon, const QColor &color);

    QQuickItem *item() const { return m_icon; }
    void setColor(const QColor &color);
    // The Icon leaves the tile. Not called when the tile goes, which writes nothing any more.
    void giveBack();

private slots:
    void apply();

private:
    QPointer<QQuickItem> m_icon;
    QColor m_color;
    QColor m_own;
};

} // namespace Material3
