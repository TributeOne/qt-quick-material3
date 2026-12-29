// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): its
// ReorderableDragStartListener and ReorderableDelayedDragStartListener
// (widgets/reorderable_list.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQuick/QQuickItem>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QPointer>

namespace Material3 {

// An extra type of this style (docs/decisions/0015): an item in a row of a ReorderableListView by
// which the row is dragged as soon as the pointer moves, a handle of the app's own:
//
//     ReorderableListView {
//         id: list
//
//         buildDefaultDragHandles: false
//         delegate: ListTile {
//             required property string name
//
//             width: ListView.view.width
//             title: name
//             trailing: ReorderableDragStartListener {
//                 Icon { name: "drag_handle" }
//             }
//         }
//     }
//
// It is as large as what is in it, or as it is made, and draws nothing. The list and the row are
// those it lies in, wherever in the row: the source's index is not needed. Its enabled is the
// source's (flutter: widgets/reorderable_list.dart:1408-1461).
//
// With a mouse the drag begins at the press, with a finger once it went 18 pixels, and a list
// around it does not scroll by that finger. An item in the listener that takes presses, a button,
// is still clicked; there the drag of a mouse begins after a pixel, and that of a finger at
// the distance at which Qt lets a list scroll (QStyleHints::startDragDistance()) instead of 18,
// so that the list is not first.
class ReorderableDragStartListener : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT

public:
    explicit ReorderableDragStartListener(QQuickItem *parent = nullptr);
    ~ReorderableDragStartListener() override;

    // For the handles of the list, which lie beside their rows and not in them
    void setRow(QQuickItem *row) { m_row = row; }

protected:
    ReorderableDragStartListener(bool delayed, QQuickItem *parent);

    void itemChange(ItemChange change, const ItemChangeData &value) override;
    bool childMouseEventFilter(QQuickItem *item, QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseUngrabEvent() override;
    void touchEvent(QTouchEvent *event) override;
    void touchUngrabEvent() override;

private slots:
    void fit();

private:
    void pressed(const QPointerEvent *event, bool own);
    void grabLost();

    const bool m_delayed = false;
    QPointer<QQuickItem> m_row;
};

// The same after a long press of 500 ms, for a listener around the whole row or a large part of
// it: until then the press scrolls the list or clicks what it is on (flutter:
// widgets/reorderable_list.dart:1477-1494). A ReorderableListView has one around every row by
// itself on iOS and Android.
class ReorderableDelayedDragStartListener : public ReorderableDragStartListener
{
    Q_OBJECT
    QML_ELEMENT

public:
    explicit ReorderableDelayedDragStartListener(QQuickItem *parent = nullptr);
};

} // namespace Material3
