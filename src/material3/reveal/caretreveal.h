// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): what its
// EditableText does to keep the caret on the screen (widgets/editable_text.dart), with
// RenderObject.showOnScreen, which goes from each scrolled view to the one around it
// (rendering/viewport.dart, widgets/single_child_scroll_view.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QList>
#include <QtCore/QMetaObject>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QRectF>

#include <memory>
#include <vector>

QT_BEGIN_NAMESPACE
class QQuickItem;
class QQuickWindow;
QT_END_NAMESPACE

namespace Material3 {

class FlickableScroll;
class ViewInsets;

// Scrolls the Flickables around a text input so that the line being edited shows, also
// above the on-screen keyboard. The style's TextField does this by itself; CaretReveal is
// for an app's other inputs, a TextArea say:
//
//     TextArea {
//         id: notes
//
//         CaretReveal {
//             input: notes
//         }
//     }
//
// It works while the input has the active focus. These make it look whether the line shows
// (flutter: widgets/editable_text.dart):
// - the input gets the focus (:4947), and the user edits or composes (:3726, :5152): it
//   scrolls there in 100 ms along fastOutSlowIn (:4558-4559)
// - the keyboard covers more of the window, ViewInsets.bottom grows (:4650-4653): it is
//   there at once, in every frame, since the inset is animated itself
// A program that sets the text, and a keyboard that covers less, move nothing (:3722-3725,
// :4650). There is one look for all that happens before a frame, after its layout, and the
// first that asks decides whether it scrolls in 100 ms (:4563-4568).
//
// What is brought into view is the line with scrollPadding above and below, and only as
// far as needed, in every Flickable around the input (a ListView and a GridView too), the
// inner ones first. What shows of one is told from its place in the window (Reveal).
//
// A page whose last inputs shall come above the keyboard gives its Flickable the room to
// scroll so far, a bottomMargin of at least what the keyboard covers of it:
//
//     Flickable {
//         bottomMargin: ViewInsets.bottom
//     }
//
// An input of several lines that lies in a Flickable of its own, as large as the lines that show,
// names it as viewport. It is scrolled like the others, but only to the line itself, without
// scrollPadding (:4053-4103, :4624-4628), and also where the rest moves nothing: with
// revealEnabled false, and at once when showCaret() is called.
//
// The user wins: a drag, a wheel or a flick ends the 100 ms, and so does anything else that
// writes contentY meanwhile.
//
// Differences from the source:
// - It also looks when a Flickable gets lower, moves down or gets more bottomMargin while
//   the keyboard is up, at once: a Dialog makes room in 100 ms of its own, so it still
//   loses height once the keyboard stands. The source's field may end covered there.
// - revealEnabled is not in the source.
// - A read-only input scrolls nothing. The source's does not at the focus either (:4947),
//   but follows a growing inset.
// - Where the user moves the cursor or the selection alone, nothing scrolls but the viewport,
//   when the input calls showCaret(), and all of them when it calls showCaretOnScreen() for a
//   drag of the selection. The source's field scrolls all (:5147-5152, :5171-5177);
//   Qt does not tell such a move from a program's. It matters for the arrow keys in an input of
//   several lines that is higher than what shows of it and has no viewport.
// - A drag on a Flickable wins over a look, too: the source's ends the drag, which Qt has
//   no way to do from outside.
// - More room below the line for the handle of a selection on Android (:4580-4591) is not
//   ported, as the handles are not.
// - Only up and down.
class CaretReveal : public QObject
{
    Q_OBJECT
    // The TextInput or TextEdit to follow, so also a TextField or a TextArea
    Q_PROPERTY(QQuickItem *input READ input WRITE setInput NOTIFY inputChanged FINAL)
    // The Flickable around the input that is its own, see above
    Q_PROPERTY(QQuickItem *viewport READ viewport WRITE setViewport NOTIFY viewportChanged FINAL)
    // The line being edited, in the input's coordinates, for an input that draws it another
    // way than cursorRectangle says. Empty: the input's cursorRectangle
    Q_PROPERTY(QRectF caretRectangle READ caretRectangle WRITE setCaretRectangle NOTIFY
               caretRectangleChanged FINAL)
    // What stays free above and below the line (flutter: widgets/editable_text.dart:888).
    // Counts from the next look on
    Q_PROPERTY(qreal scrollPadding READ scrollPadding WRITE setScrollPadding NOTIFY
               scrollPaddingChanged FINAL)
    // Whether it scrolls the Flickables that are not the viewport, for an app that wants
    // something else to show first. It is asked in the frame that would scroll; false stops a
    // scroll that runs, at once, and true scrolls nothing by itself
    Q_PROPERTY(bool revealEnabled READ isRevealEnabled WRITE setRevealEnabled NOTIFY
               revealEnabledChanged FINAL)
    QML_ELEMENT

public:
    explicit CaretReveal(QObject *parent = nullptr);
    ~CaretReveal() override;

    QQuickItem *input() const { return m_input; }
    void setInput(QQuickItem *input);

    QQuickItem *viewport() const { return m_viewport; }
    void setViewport(QQuickItem *viewport);

    QRectF caretRectangle() const { return m_caretRectangle; }
    void setCaretRectangle(const QRectF &rectangle);

    qreal scrollPadding() const { return m_scrollPadding; }
    void setScrollPadding(qreal padding);

    bool isRevealEnabled() const { return m_revealEnabled; }
    void setRevealEnabled(bool enabled);

    // The cursor has moved, without an edit: scrolls the viewport to it, in the next frame and
    // at once
    Q_INVOKABLE void showCaret();
    // The drag of a selection has moved the cursor: brings it into view in the viewport and in
    // every Flickable around it, in the next frame, at once and without scrollPadding, also in
    // a read-only input (EditableText.bringIntoView with RenderObject.showOnScreen, flutter:
    // widgets/editable_text.dart:4781-4803, :5171-5177). Without inViewport, not in the
    // viewport, only in the Flickables around it
    Q_INVOKABLE void showCaretOnScreen(bool inViewport = true);

signals:
    void inputChanged();
    void viewportChanged();
    void caretRectangleChanged();
    void scrollPaddingChanged();
    void revealEnabledChanged();

private slots:
    // connected by name: the signals are those of Qt's private classes
    void edited();
    void placeChanged();

private:
    void focusChanged();
    void follow();
    void unfollow();
    void insetChanged();
    void findFlickables();
    bool rememberPlaces();
    static void retire(std::vector<std::unique_ptr<FlickableScroll>> scrolls);
    void stopScrolling();
    void schedule(bool animated);
    void look();
    qreal inset() const;

    QPointer<QQuickItem> m_input;
    QPointer<QQuickItem> m_viewport;
    QMetaObject::Connection m_focusConnection;
    QRectF m_caretRectangle;
    qreal m_scrollPadding = 20; // flutter: widgets/editable_text.dart:888
    bool m_revealEnabled = true;

    // While the input has the focus
    bool m_following = false;
    QList<QMetaObject::Connection> m_inputConnections;
    // to the Flickables and the items around them
    QList<QMetaObject::Connection> m_flickableConnections;
    QPointer<ViewInsets> m_insets;
    qreal m_lastInset = 0;
    // The Flickables around the input, the innermost first
    std::vector<std::unique_ptr<FlickableScroll>> m_scrolls;
    // The part of the outermost one that the keyboard covered when last seen
    qreal m_lastPart = 0;

    // While a look is due
    QMetaObject::Connection m_frameConnection;
    bool m_due = false;
    bool m_animated = false;
    // only showCaret() has asked
    bool m_viewportOnly = false;
    // showCaretOnScreen() has asked, and whether for the viewport too
    bool m_onScreen = false;
    bool m_onScreenViewport = true;
};

} // namespace Material3
