// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter), see
// caretreveal.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "caretreveal.h"
#include "flickablescroll_p.h"
#include "reveal.h"
#include "viewinsets/viewinsets.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethod>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>

#include <algorithm>
#include <utility>

namespace Material3 {

// _caretAnimationDuration and _caretAnimationCurve, Curves.fastOutSlowIn (flutter:
// widgets/editable_text.dart:4558-4559, animation/curves.dart:1867)
static constexpr int duration = 100;
static constexpr Cubic fastOutSlowIn { 0.4, 0.0, 0.2, 1.0 };

static void disconnectAll(QList<QMetaObject::Connection> &connections)
{
    for (const QMetaObject::Connection &connection : std::as_const(connections))
        QObject::disconnect(connection);
    connections.clear();
}

CaretReveal::CaretReveal(QObject *parent) : QObject(parent) { }

CaretReveal::~CaretReveal()
{
    unfollow();
}

void CaretReveal::setInput(QQuickItem *input)
{
    if (m_input == input)
        return;
    unfollow();
    disconnect(m_focusConnection);
    m_input = input;
    if (input) {
        m_focusConnection = connect(input, &QQuickItem::activeFocusChanged, this,
                                    &CaretReveal::focusChanged);
    }
    focusChanged();
    emit inputChanged();
}

void CaretReveal::setViewport(QQuickItem *viewport)
{
    if (m_viewport == viewport)
        return;
    m_viewport = viewport;
    emit viewportChanged();
}

void CaretReveal::setCaretRectangle(const QRectF &rectangle)
{
    if (m_caretRectangle == rectangle)
        return;
    m_caretRectangle = rectangle;
    emit caretRectangleChanged();
}

void CaretReveal::setScrollPadding(qreal padding)
{
    if (m_scrollPadding == padding)
        return;
    m_scrollPadding = padding;
    emit scrollPaddingChanged();
}

void CaretReveal::setRevealEnabled(bool enabled)
{
    if (m_revealEnabled == enabled)
        return;
    m_revealEnabled = enabled;
    if (!enabled)
        stopScrolling();
    emit revealEnabledChanged();
}

void CaretReveal::focusChanged()
{
    const bool focused = m_input && m_input->hasActiveFocus();
    if (focused == m_following)
        return;
    if (focused)
        follow();
    else
        unfollow();
}

void CaretReveal::follow()
{
    m_following = true;
    if (QQmlEngine *engine = qmlEngine(m_input))
        m_insets = engine->singletonInstance<ViewInsets *>("Material3", "ViewInsets");
    if (m_insets)
        connect(m_insets, &ViewInsets::bottomChanged, this, &CaretReveal::insetChanged);
    // by name, as TextInput and TextEdit have them and their classes are private. What is
    // composed is no edit of the text yet.
    m_inputConnections = {
        connect(m_input, SIGNAL(textEdited()), this, SLOT(edited())),
        connect(m_input, SIGNAL(preeditTextChanged()), this, SLOT(edited())),
    };
    m_lastInset = inset();
    findFlickables();
    // flutter: widgets/editable_text.dart:4947
    schedule(true);
}

void CaretReveal::unfollow()
{
    if (!m_following)
        return;
    m_following = false;
    m_due = false;
    m_viewportOnly = false;
    disconnect(m_frameConnection);
    if (m_insets)
        disconnect(m_insets, nullptr, this, nullptr);
    // not by name: an input that is being destroyed is a TextInput no more
    disconnectAll(m_inputConnections);
    disconnectAll(m_flickableConnections);
    retire(std::move(m_scrolls));
    m_scrolls.clear();
}

// Lets go of the Flickables at once. The objects go later: one of them may just be writing
// contentY, and a handler of the app's, which hears of that, took the focus away.
void CaretReveal::retire(std::vector<std::unique_ptr<FlickableScroll>> scrolls)
{
    for (auto &scroll : scrolls) {
        if (!scroll)
            continue;
        scroll->stop();
        scroll.release()->deleteLater();
    }
}

// The Flickables around the input as they are now. One that was there before keeps its
// scroll, which may be running. An input that is moved to another place loses the focus and
// gets it again (Qt 6.11.3: QQuickItem::setParentItem()), which begins anew.
void CaretReveal::findFlickables()
{
    std::vector<QQuickItem *> flickables;
    for (QQuickItem *item = m_input->parentItem(); item; item = item->parentItem()) {
        if (FlickableScroll::scrolls(item, m_input))
            flickables.push_back(item);
    }
    const bool same = std::equal(m_scrolls.cbegin(), m_scrolls.cend(), flickables.cbegin(),
                                 flickables.cend(), [](const auto &scroll, QQuickItem *item) {
                                     return scroll->flickable() == item;
                                 });
    if (same)
        return;

    disconnectAll(m_flickableConnections);
    std::vector<std::unique_ptr<FlickableScroll>> scrolls;
    for (QQuickItem *flickable : flickables) {
        const auto known = std::find_if(
                m_scrolls.begin(), m_scrolls.end(),
                [flickable](const auto &scroll) {
                    return scroll && scroll->flickable() == flickable;
                });
        scrolls.push_back(known != m_scrolls.end()
                                  ? std::move(*known)
                                  : std::make_unique<FlickableScroll>(
                                          flickable, Qt::Vertical, duration, fastOutSlowIn));
        m_flickableConnections
                << connect(flickable, &QQuickItem::heightChanged, this, &CaretReveal::placeChanged)
                << connect(flickable, SIGNAL(bottomMarginChanged()), this, SLOT(placeChanged()));
    }
    m_scrolls.swap(scrolls);
    retire(std::move(scrolls));
    if (!flickables.empty()) {
        // What moves the outermost one in the window. The inner ones move with every scroll
        // around them, which is the user's.
        for (QQuickItem *item = flickables.back(); item; item = item->parentItem()) {
            m_flickableConnections
                    << connect(item, &QQuickItem::yChanged, this, &CaretReveal::placeChanged);
        }
    }
    rememberPlaces();
}

// Notes where the Flickables are; returns whether one got lower or has more margin, or the
// outermost one shows less
bool CaretReveal::rememberPlaces()
{
    bool less = false;
    for (const auto &scroll : m_scrolls) {
        const QQuickItem *flickable = scroll->flickable();
        if (!flickable)
            continue;
        const qreal bottomMargin = flickable->property("bottomMargin").toReal();
        less = less || flickable->height() < scroll->height || bottomMargin > scroll->bottomMargin;
        scroll->height = flickable->height();
        scroll->bottomMargin = bottomMargin;
    }
    if (!m_scrolls.empty() && m_scrolls.back()->flickable()) {
        const QQuickItem *flickable = m_scrolls.back()->flickable();
        const qreal part = Reveal::keyboardPart(flickable, inset());
        less = less || part > m_lastPart;
        m_lastPart = part;
    }
    return less;
}

qreal CaretReveal::inset() const
{
    return m_insets ? m_insets->bottom() : 0;
}

void CaretReveal::edited()
{
    // flutter: widgets/editable_text.dart:3726, 5152
    schedule(true);
}

void CaretReveal::insetChanged()
{
    const qreal bottom = inset();
    const bool grows = bottom > m_lastInset;
    m_lastInset = bottom;
    rememberPlaces();
    // flutter: widgets/editable_text.dart:4650-4653
    if (grows)
        schedule(false);
}

void CaretReveal::placeChanged()
{
    if (rememberPlaces() && inset() > 0)
        schedule(false);
}

void CaretReveal::stopScrolling()
{
    for (const auto &scroll : m_scrolls) {
        if (scroll->flickable() != m_viewport)
            scroll->stop();
    }
}

void CaretReveal::showCaret()
{
    if (m_due || !m_viewport)
        return;
    schedule(false);
    m_viewportOnly = m_due;
}

void CaretReveal::showCaretOnScreen(bool inViewport)
{
    // a look that is due for the viewport only now looks at all, at once
    m_viewportOnly = false;
    m_onScreen = true;
    m_onScreenViewport = inViewport;
    schedule(false);
    // at once, also where an animated look was due already
    if (m_due)
        m_animated = false;
    else
        m_onScreen = false;
}

// Asks for a look at the end of the next frame, when its layout is done (flutter: widgets/
// editable_text.dart:4563-4570)
void CaretReveal::schedule(bool animated)
{
    QQuickWindow *window = m_input ? m_input->window() : nullptr;
    if (!m_following || !window)
        return;
    if (m_due) {
        // an edit moves the cursor too, and may tell of that first
        if (std::exchange(m_viewportOnly, false))
            m_animated = animated;
        return;
    }
    m_due = true;
    m_animated = animated;
    // after the items were polished and before they are drawn
    m_frameConnection = connect(window, &QQuickWindow::afterAnimating, this, &CaretReveal::look,
                                Qt::SingleShotConnection);
    window->update();
}

void CaretReveal::look()
{
    m_due = false;
    const bool viewportOnly = std::exchange(m_viewportOnly, false);
    const bool onScreen = std::exchange(m_onScreen, false);
    if (!m_input || (!viewportOnly && !onScreen && m_input->property("readOnly").toBool()))
        return;
    const bool all = m_revealEnabled && !viewportOnly;
    if (!all && !m_viewport)
        return;
    findFlickables();
    const QRectF line = m_caretRectangle.isEmpty() ? m_input->property("cursorRectangle").toRectF()
                                                   : m_caretRectangle;
    // Each write of contentY is heard by the app, which may do anything then: take the focus
    // away, or the field
    const QPointer<CaretReveal> self(this);
    QList<QPointer<FlickableScroll>> scrolls;
    for (const auto &scroll : m_scrolls)
        scrolls << scroll.get();
    const qreal bottomInset = inset();
    // What the inner Flickables will have moved the line by when they are done
    qreal moved = 0;
    for (const QPointer<FlickableScroll> &scroll : std::as_const(scrolls)) {
        if (!self || !m_following || !m_input || !scroll || !scroll->flickable())
            return;
        QQuickItem *flickable = scroll->flickable();
        const bool isViewport = flickable == m_viewport;
        if (!all && !isViewport)
            continue;
        if (onScreen && isViewport && !m_onScreenViewport)
            continue;
        const qreal padding = isViewport || onScreen ? 0 : m_scrollPadding;
        const auto *content = flickable->property("contentItem").value<QQuickItem *>();
        const QRectF part = m_input->mapRectToItem(content, line).translated(0, -moved);
        const qreal contentY = flickable->property("contentY").toReal();
        const qreal place = Reveal::offset(flickable, part.top() - padding,
                                           part.bottom() + padding, bottomInset);
        // what is at its place goes on if it is scrolling
        if (place != contentY && scroll->scrollTo(place, m_animated) && m_animated)
            moved += place - contentY;
    }
    for (const QPointer<FlickableScroll> &scroll : std::as_const(scrolls)) {
        if (!self || !m_following)
            return;
        if (scroll)
            scroll->takeOver();
    }
    // Qt tells the input method where the field is at the end of a polish, if it has moved since
    // the frame before (Qt 6.11.3: qquickwindow.cpp, polishItems()). What was written here comes
    // after the polish and counts as drawn at the next one, so the last move of a field would never
    // be told, and on iOS the handles of a selection would stand beside it.
    if (self && m_input && m_input == QGuiApplication::focusObject()) {
        QGuiApplication::inputMethod()->setInputItemTransform(
                m_input->itemTransform(nullptr, nullptr));
    }
}

} // namespace Material3
