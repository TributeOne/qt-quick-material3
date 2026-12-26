// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the text style around the leading and the trailing
// widget of its ListTile (list_tile.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtGui/QColor>
#include <QtGui/QFont>
#include <QtQuick/QQuickItem>

namespace Material3 {

class ListTileTexts;
class Theme;

// Gives a Label before or after the texts of a tile the tile's style, as the DefaultTextStyle
// around them does (list_tile.dart:896-918, 957-963), where the app gave it none. Not for apps;
// made by ListTileTexts for a Label only.
//
// Nobody tells who set a value, so it is compared: a font that is the one a Label inherits in
// the tile, a color that is every Label's (Label.qml), and a line height that follows from its
// font are nobody's, and become the tile's; so does what was written here before. Anything else
// is the app's. Each is asked again when it changes: it is written past QML, which leaves the
// app's binding in place (color: wrong ? error : onSurface), and that has its turn then.
class ListTileLabel : public QObject
{
    Q_OBJECT

public:
    ListTileLabel(QQuickItem *label, ListTileTexts *texts);

    QQuickItem *item() const { return m_label; }

private slots:
    void apply();

private:
    QPointer<QQuickItem> m_label;
    ListTileTexts *m_texts;
    Theme *m_theme;
    // What was written last
    QColor m_color;
    QFont m_font;
    qreal m_lineHeight = -1;
    bool m_fontIsTile = false;
};

} // namespace Material3
