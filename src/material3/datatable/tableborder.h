// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): its TableBorder
// (rendering/table_border.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtGui/QColor>
#include <QtCore/QObject>

namespace Material3 {

// The lines around a DataTable and between its cells, the group DataTable.border. They lie over
// the cells and take no room.
//
//     border.width: 1                      // TableBorder.all
//     border.color: Theme.colorScheme.outline
//     border.radius: 12
//
//     border.horizontalInside: 1           // only between the rows
//
// width is that of every line that has none of its own; 0, the default, is no line. The others
// are below 0 by default, which is width. radius rounds the corners when the four outer lines are
// alike. One color holds for all of them.
class TableBorder : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal width MEMBER m_width NOTIFY changed FINAL)
    Q_PROPERTY(qreal top MEMBER m_top NOTIFY changed FINAL)
    Q_PROPERTY(qreal right MEMBER m_right NOTIFY changed FINAL)
    Q_PROPERTY(qreal bottom MEMBER m_bottom NOTIFY changed FINAL)
    Q_PROPERTY(qreal left MEMBER m_left NOTIFY changed FINAL)
    Q_PROPERTY(qreal horizontalInside MEMBER m_horizontalInside NOTIFY changed FINAL)
    Q_PROPERTY(qreal verticalInside MEMBER m_verticalInside NOTIFY changed FINAL)
    Q_PROPERTY(qreal radius MEMBER m_radius NOTIFY changed FINAL)
    Q_PROPERTY(QColor color MEMBER m_color NOTIFY changed FINAL)
    // Whether there is any line
    Q_PROPERTY(bool visible READ isVisible NOTIFY changed FINAL)
    QML_ELEMENT
    QML_UNCREATABLE("The group border of a DataTable")

public:
    explicit TableBorder(QObject *parent = nullptr) : QObject(parent) { }

    bool isVisible() const
    {
        for (const qreal own : { m_top, m_right, m_bottom, m_left, m_horizontalInside,
                                 m_verticalInside }) {
            if ((own < 0 ? m_width : own) > 0)
                return true;
        }
        return false;
    }

signals:
    void changed();

private:
    qreal m_width = 0;
    qreal m_top = -1;
    qreal m_right = -1;
    qreal m_bottom = -1;
    qreal m_left = -1;
    qreal m_horizontalInside = -1;
    qreal m_verticalInside = -1;
    qreal m_radius = 0;
    // BorderSide (flutter: painting/borders.dart:70)
    QColor m_color { Qt::black };
};

} // namespace Material3
