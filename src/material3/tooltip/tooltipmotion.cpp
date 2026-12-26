// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0) and the Flutter
// framework, see tooltipmotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "tooltipmotion.h"

#include <QtCore/QtGlobal>

namespace Material3 {

TooltipMotion::TooltipMotion(QObject *parent) : QObject(parent) { }

qreal TooltipMotion::opacity(qreal progress)
{
    // Cubic.transform is 0 and 1 at the ends (flutter 3.47.9: animation/curves.dart:407-412)
    return curve.transform(progress);
}

QPointF TooltipMotion::position(QSizeF size, QSizeF childSize, QPointF target,
                                qreal verticalOffset, bool preferBelow)
{
    const qreal margin = screenMargin;
    // painting/geometry.dart:50-60
    const bool fitsBelow =
            target.y() + verticalOffset + childSize.height() <= size.height() - margin;
    const bool fitsAbove = target.y() - verticalOffset - childSize.height() >= margin;
    const bool below = fitsAbove == fitsBelow ? preferBelow : fitsBelow;
    const qreal y = below ? qMin(target.y() + verticalOffset, size.height() - margin)
                          : qMax(target.y() - verticalOffset - childSize.height(), margin);
    // painting/geometry.dart:61-66
    const qreal flexibleSpace = size.width() - childSize.width();
    const qreal x = flexibleSpace <= 2 * margin
            ? flexibleSpace / 2.0
            : qBound(margin, target.x() - childSize.width() / 2, flexibleSpace - margin);
    return QPointF(x, y);
}

bool TooltipMotion::usesChildren(QQuickItem *item)
{
    if (!item)
        return false;
    // by the names of Qt's classes, which have no public header: the types of
    // QtQuick.Layouts, Row, Column, Grid and Flow, PathView, and Container, which takes its
    // own children for entries too
    for (const char *name : { "QQuickLayout", "QQuickBasePositioner", "QQuickPathView",
                              "QQuickContainer" }) {
        if (item->inherits(name))
            return true;
    }
    // The content of a Container, a Pane, a Popup or a view. The content of a plain
    // Flickable is only moved, unless the Flickable is such a content itself.
    QQuickItem *parent = item->parentItem();
    if (!parent || parent->property("contentItem").value<QQuickItem *>() != item)
        return false;
    if (parent->inherits("QQuickFlickable") && !parent->inherits("QQuickItemView"))
        return usesChildren(parent);
    return true;
}

} // namespace Material3
