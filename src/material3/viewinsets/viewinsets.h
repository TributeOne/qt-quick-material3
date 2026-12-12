// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the
// bottom of its MediaQueryData.viewInsets (widgets/media_query.dart), which the engine
// fills on iOS with the part of the view that the docked keyboard covers
// (engine/src/flutter/shell/platform/darwin/ios/framework/Source/
// FlutterKeyboardInsetManager.mm).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QList>
#include <QtCore/QMetaObject>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QRectF>

QT_BEGIN_NAMESPACE
class QWindow;
QT_END_NAMESPACE

namespace Material3 {

class ViewInsetsTestAccess;

// The singleton ViewInsets: what the source's MediaQuery.viewInsetsOf(context).bottom is,
// the height of the lower part of the window that the on-screen keyboard covers, 0 while
// there is none. By default it is measured from what Qt reports of the keyboard (below);
// on the desktop that is always 0.
//
// Content that has to stay above the keyboard pads itself with it, as in the source:
//
//     ColumnLayout {
//         TextField { ... }
//
//         FilledButton {
//             Layout.bottomMargin: 24 + ViewInsets.bottom
//         }
//     }
//
// The value is the keyboard's as Qt reports it, without an animation in between: the
// source's inset follows the system's keyboard animation frame by frame
// (FlutterKeyboardInsetManager.mm:248-315), and Qt reports only where the keyboard begins
// and ends, not its frames or its curve. What eases it (Dialog does, as the source's
// Dialog does) says so with its own animation.
//
// An app that knows the keyboard better, frame by frame from the platform say, assigns
// bottom, and the value holds until it is reset; then bottom follows Qt's report again.
// Resetting is assigning undefined in QML, as with the properties of Theme:
//
//     ViewInsets.bottom = keyboardHeight   // the app's value, from now on
//     ViewInsets.bottom = undefined        // Qt's report again
//
// A Binding with the target ViewInsets keeps bottom at an app's value while it is in
// effect; when it no longer is, it writes back the value it found (Qt's
// RestoreBindingOrValue), which then holds as an assigned value too: the app resets bottom
// after it. 0 is a value like any other and does not reset.
//
// It is measured from the keyboard's height, the window and the screen: the keyboard is
// taken to be docked at the lower edge of the screen, and the inset is the part of the
// window it covers (FlutterKeyboardInsetManager.mm:226-246). Qt reports the keyboard's
// rectangle in window coordinates, and while it has scrolled the window for the cursor on
// iOS the rectangle's y is shifted by that scroll; its height is right from the moment
// the keyboard begins to show. The window is the one with the focus, which is the one the
// keyboard types into.
class ViewInsets : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal bottom READ bottom WRITE setBottom RESET resetBottom NOTIFY bottomChanged
               FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit ViewInsets(QObject *parent = nullptr);

    // The app's value while it assigned one, else the measured inset
    qreal bottom() const { return m_assigned ? m_assignedBottom : m_measuredBottom; }
    void setBottom(qreal bottom);
    void resetBottom();

    // The part of the window, in its own units, that a keyboard of the given height covers
    // when it is docked at the lower edge of the screen; window and screen in the
    // coordinates of the desktop. 0 while the keyboard is not visible, and while its height
    // is 0, which is how Qt reports a keyboard whose geometry it does not know (a floating
    // one); the source gives a floating keyboard no inset either
    // (FlutterKeyboardInsetManager.mm:230-246).
    static qreal keyboardInset(bool visible, qreal keyboardHeight, const QRectF &window,
                               const QRectF &screen);

signals:
    void bottomChanged();

private:
    friend class ViewInsetsTestAccess;

    void watchWindow(QWindow *window);
    void update();
    // What Qt's report of the keyboard gives; bottom while no value is assigned
    void setMeasured(qreal bottom);

    QPointer<QWindow> m_window;
    QList<QMetaObject::Connection> m_windowConnections;
    qreal m_measuredBottom = 0;
    qreal m_assignedBottom = 0;
    bool m_assigned = false;
};

} // namespace Material3
