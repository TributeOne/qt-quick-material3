// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): where a
// scrolled view has to stand so that a part of its content shows, its
// RenderViewportBase.showInViewport with RevealedOffset.clampOffset
// (rendering/viewport.dart) and the bounds of ScrollPosition.moveTo
// (widgets/scroll_position.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QPointer>

#include <utility>

QT_BEGIN_NAMESPACE
class QJSEngine;
class QQmlEngine;
class QQuickItem;
QT_END_NAMESPACE

namespace Material3 {

class ViewInsets;

// The singleton Reveal: where a Flickable has to stand so that a part of its content
// shows. CaretReveal scrolls there for the line of a text input; an app asks it for lines
// of its own, an error text say:
//
//     flickable.contentY = Reveal.offset(flickable, label.y, label.y + label.height)
//
// The source lays its body out above the keyboard (scaffold.dart, resizeToAvoidBottomInset)
// and its views know nothing of the keyboard. Here the page keeps its size, and what the
// keyboard covers of a Flickable counts as not shown (shownHeight()). So does what its
// topMargin and its bottomMargin cover, a bar that lies over the page say. A bar that gets
// lower as the content scrolls tells how much of it stays (setCovered()).
class Reveal : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    static Reveal *create(QQmlEngine *engine, QJSEngine *);

    // The contentY at which the content from top to bottom, in the coordinates of the
    // Flickable's contentItem, shows in full: the nearest one, the present one when it
    // shows already, and always within what the Flickable can scroll to, its margins
    // included. It shows between the two margins, at the top below what setCovered() has
    // told instead. The present one for an item that is no Flickable.
    Q_INVOKABLE qreal offset(QQuickItem *flickable, qreal top, qreal bottom) const;
    // The same over a keyboard that covers the given height of the window
    static qreal offset(QQuickItem *flickable, qreal top, qreal bottom, qreal inset);

    // The nearest contentY at which the content from top to bottom lies in the uppermost
    // shown pixels of the view, bounded by first and last. It knows no top margin: offset()
    // takes it off the top.
    static qreal nearest(qreal contentY, qreal shown, qreal top, qreal bottom, qreal first,
                         qreal last);
    // How much of a view of the given height shows, from its top: without the larger of its
    // bottom margin, which something covers, and of what the keyboard covers of it. All of
    // it when nothing is left: such a view can do nothing about the keyboard, only a view
    // around it can.
    static qreal shownHeight(qreal height, qreal bottomMargin, qreal keyboardPart);
    // The part of an item, in its own units and from its lower edge, that a keyboard
    // covers which takes the lowest inset of the window; 0 without a window
    static qreal keyboardPart(const QQuickItem *item, qreal inset);
    // The first and the last contentY a Flickable can scroll to, or contentX for the
    // horizontal orientation, its margins included
    static std::pair<qreal, qreal> ends(const QQuickItem *flickable,
                                        Qt::Orientation orientation = Qt::Vertical);
    // How much of a Flickable's begin is covered wherever it stands, for offset(), instead of its
    // topMargin: what stays of a bar that takes the margin for its whole height, the source's
    // maxScrollObstructionExtent (flutter: rendering/sliver.dart:795). One value for a
    // Flickable, that of the last call, until resetCovered()
    static void setCovered(QQuickItem *flickable, qreal height);
    static void resetCovered(QQuickItem *flickable);

private:
    explicit Reveal(ViewInsets *insets);

    QPointer<ViewInsets> m_insets;
};

} // namespace Material3
