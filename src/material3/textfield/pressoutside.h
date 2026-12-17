// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): what its text
// field does when something else is pressed (widgets/editable_text.dart, widgets/tap_region.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QPointer>

QT_BEGIN_NAMESPACE
class QPointF;
class QQuickItem;
QT_END_NAMESPACE

namespace Material3 {

// Has a text field give up the focus when something else is pressed. It is the inside of
// TextField and not an interface for apps, and it is there while the field has the focus.
//
// The source's field does so for every press of a mouse or a stylus, and on Linux, macOS and
// Windows for a finger as well; on the others a finger leaves it alone, and the on-screen
// keyboard stays (editable_text.dart:6880-6910). Nothing at all may lie under the press.
//
// So the presses are read off the window's events, before an item gets them, and with a filter of
// the application, since the overlay of an open popup filters the window's and takes some (Qt
// 6.11.3: qquickoverlay.cpp, eventFilter()). None is taken:
// what lies there has its press as ever. What follows is done when the press has been
// delivered, if the field has the focus still, and in any case before the release is: in a click
// the app may give the field the focus back, for an error in what was typed.
//
// Another text input under the press counts as inside, as all fields of the source are in one
// group (TextFieldTapRegion): it takes the focus itself, and Qt's does so only when the button
// comes up. The on-screen keyboard does not go away and come back between two fields.
//
// The focus goes to the field's focus scope and to no other item, and the next Tab begins at the
// first one, as in the source (widgets/focus_manager.dart:937-948).
//
// On iOS the keyboard is closed first and the focus taken then. Qt tells UIKit twice that the text
// has changed when a field loses the focus (Qt 6.11.3: qquickdeliveryagent.cpp, clearFocusInScope()),
// and with the keyboard still up nothing moves meanwhile. Closing it takes the focus from the
// whole window (qiostextresponder.mm, resignFirstResponder), so the outermost focus scope gets it
// back, without the field. The Done key needs nothing of this: Qt closes the keyboard first there
// (insertText:).
//
// Inside are the field with its icons and its helper text, the combo box it is the input of, the
// handles and the toolbar of its selection (TextSelectionHandle.qml, TextSelectionToolbar.qml,
// DesktopTextSelectionToolbar.qml: items in the overlay that name the field in selectionOf, as the
// source's are in its TextFieldTapRegion, widgets/text_selection.dart:1803-1806, :1980-1981), and
// the popups of both, a context menu or the list of the combo box. A popup that is a window of its
// own is never outside: its presses are not this window's.
class PressOutside : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *field READ field WRITE setField NOTIFY fieldChanged FINAL)
    Q_PROPERTY(bool sparesFingers READ sparesFingers WRITE setSparesFingers
               NOTIFY sparesFingersChanged FINAL)
    QML_ELEMENT

public:
    explicit PressOutside(QObject *parent = nullptr);

    QQuickItem *field() const { return m_field; }
    void setField(QQuickItem *field);

    // Whether a finger leaves the focus alone
    bool sparesFingers() const { return m_sparesFingers; }
    void setSparesFingers(bool spares);

    bool eventFilter(QObject *watched, QEvent *event) override;

    // What asks the platform: whether the on-screen keyboard is up and has to go before the focus,
    // and QInputMethod::hide(). Tests put others here.
    static bool (*keyboardClosesFirst)();
    static void (*hideKeyboard)();

signals:
    void fieldChanged();
    void sparesFingersChanged();

private:
    bool isWindow(const QObject *watched) const;
    void pressed(const QPointF &position);
    void letGo();
    bool isInside(const QPointF &position) const;
    // the field, or the combo box it is the input of
    QQuickItem *owner() const;

    QPointer<QQuickItem> m_field;
    bool m_sparesFingers = false;
    // a press was outside, and the focus has not gone yet
    bool m_letsGo = false;
};

} // namespace Material3
