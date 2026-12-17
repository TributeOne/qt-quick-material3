// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the long press
// of a text that goes on into a drag (widgets/text_selection.dart, gestures/long_press.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QPointF>

QT_BEGIN_NAMESPACE
class QEvent;
class QTouchEvent;
class QQuickItem;
class QWindow;
QT_END_NAMESPACE

namespace Material3 {

// The finger of a long press on a text, held after the press was recognized: the inside of
// TextSelectionHandles and not for apps.
//
// Once the source's long press has won, every move of its finger is the long press's, however
// far it goes (onSingleLongTapMoveUpdate; the recognizer has no postAcceptSlopTolerance,
// flutter: gestures/long_press.dart:283), and nothing else takes the finger: the Scrollables
// around the text have lost to it. In Qt the editor has the finger (the press that Qt
// synthesizes for it from the touch), and a Flickable around it takes it from the editor once it
// moves far enough, unless the editor keeps it (Qt 6.11.3: qquickflickable.cpp,
// filterPointerEvent()). So from hold() until the finger is up the editor keeps it
// (QQuickItem::setKeepMouseGrab(), setKeepTouchGrab()), and the moves of the finger and its
// release are reported here, read off the window's events with an event filter before an item
// gets them, none taken: they are seen whatever item has the finger.
class LongPressDrag : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *editor READ editor WRITE setEditor NOTIFY editorChanged FINAL)
    Q_PROPERTY(bool holding READ holding NOTIFY holdingChanged FINAL)
    QML_ELEMENT

public:
    explicit LongPressDrag(QObject *parent = nullptr);
    ~LongPressDrag() override;

    QQuickItem *editor() const { return m_editor; }
    void setEditor(QQuickItem *editor);

    bool holding() const { return m_holding; }

    // The long press was recognized while the finger is down
    Q_INVOKABLE void hold();
    // Done with it before the finger is up: the editor gives the finger up as ever
    Q_INVOKABLE void stop();

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void editorChanged();
    void holdingChanged();
    // The finger moved, to a place of the editor
    void moved(QPointF position);
    // The finger is up, or was taken away
    void ended();
    // Another finger was tapped while it holds (pressed and lifted again); it goes on with its
    // own finger, which other fingers do not move (decision 0024)
    void otherTapped();

private:
    void setHolding(bool holding);
    void touched(const QTouchEvent *touch);

    QPointer<QQuickItem> m_editor;
    // the window whose events are read while the long press holds
    QPointer<QWindow> m_window;
    bool m_holding = false;
    // the touch point of its finger, -1 until a touch event has told; the other fingers
    // pressed meanwhile
    int m_pointId = -1;
    QList<int> m_others;
    // what the editor had before
    bool m_keptMouse = false;
    bool m_keptTouch = false;
};

} // namespace Material3
