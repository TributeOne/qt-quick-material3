// SPDX-License-Identifier: BSD-3-Clause
// Derived from Compose Material 3 and Compose Animation, see datepickerslide.h.
// Copyright 2022 The Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "datepickerslide.h"

#include "motion/itemseen.h"
#include "spring/springcontroller.h"
#include "spring/springs.h"

#include <QtCore/QPointer>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>

#include <algorithm>
#include <optional>

namespace Material3 {

// DefaultAlphaAndScaleSpring and DefaultOffsetAnimationSpec (EnterExitTransition.kt:1253-1261):
// the stiffness Spring.StiffnessMediumLow and the damping ratio 1, a coefficient of
// 2 sqrt(400) (compose animation core 1.12.0: VectorizedAnimationSpec.kt:804, 836)
static constexpr SpringDescription backAgain { 1.0, 400.0, 40.0 };

struct DatePickerSlide::Way
{
    Way(double away, double opacity)
        : away(backAgain, away)
        , opacity(backAgain, opacity)
    {
        this->away.snapToEnd = true;
        this->opacity.snapToEnd = true;
    }

    void go(bool in, const SpringDescription &place, const SpringDescription &fade)
    {
        away.spring = place;
        away.animateTo(in ? 0.0 : 1.0);
        opacity.spring = fade;
        opacity.animateTo(in ? 1.0 : 0.0);
    }
    bool isRunning() const { return away.isRunning() || opacity.isRunning(); }

    SpringController away;
    SpringController opacity;
};

DatePickerSlide::DatePickerSlide(QObject *parent) : QObject(parent) { }

DatePickerSlide::~DatePickerSlide() = default;

void DatePickerSlide::setShown(bool shown)
{
    if (m_shown == shown)
        return;
    m_shown = shown;
    // before the content is made, which may take the focus only where it answers
    const QPointer<DatePickerSlide> alive(this);
    emit shownChanged();
    if (alive && m_complete && m_shown == shown)
        change();
}

void DatePickerSlide::componentComplete()
{
    m_complete = true;
    settle(false);
}

void DatePickerSlide::setContent(QQuickItem *content)
{
    if (m_content == content)
        return;
    m_content = content;
    emit contentChanged();
}

void DatePickerSlide::change()
{
    const std::optional<Theme::MotionScheme> scheme = Springs::expressiveScheme(this);
    // a change that nobody sees has no way to show
    if (!scheme || !isSeen(qobject_cast<QQuickItem *>(parent()))) {
        settle(true);
        return;
    }
    const bool turns = m_way != nullptr;
    if (!turns)
        m_way = std::make_unique<Way>(m_away, m_opacity);
    if (!m_shown) {
        m_way->go(false, Springs::spring(*scheme, Springs::DefaultSpatial),
                  Springs::spring(*scheme, Springs::FastEffects));
    } else if (turns) {
        m_way->go(true, backAgain, backAgain);
    } else {
        m_way->go(true, Springs::spring(*scheme, Springs::DefaultSpatial),
                  Springs::spring(*scheme, Springs::DefaultEffects));
    }
    MotionClock::run(this);

    const QPointer<DatePickerSlide> alive(this);
    if (!turns)
        emit movingChanged();
    if (alive && !m_shown)
        silence();
    if (alive && m_shown)
        setThere(false);
    if (alive && m_shown) {
        m_mask.take();
        setThere(true);
    }
}

// It is not made to answer again: a content that comes back is a new one
void DatePickerSlide::silence()
{
    if (!m_content)
        return;
    m_mask.put(m_content);
    const QPointer<QQuickItem> content(m_content);
    // first of all: Qt leaves the item with the focus on the way of the Tab key, with a warning
    // (Qt 6.11.3: qquickitem.cpp, setActiveFocusOnTab())
    if (content->hasFocus())
        content->setFocus(false, Qt::OtherFocusReason);
    QList<QPointer<QQuickItem>> items { content };
    for (qsizetype i = 0; i < items.size(); ++i) {
        // the app may hear of a press that is taken away
        const QPointer<QQuickItem> item = items.at(i);
        if (!item)
            continue;
        const QList<QQuickItem *> children = item->childItems();
        for (QQuickItem *child : children)
            items.append(child);
        item->setActiveFocusOnTab(false);
        item->ungrabTouchPoints();
        if (item && item->window() && item->window()->mouseGrabberItem() == item)
            item->ungrabMouse();
    }
}

void DatePickerSlide::advance(double milliseconds)
{
    // the clock goes through its clients once more after one was settled
    if (!m_way)
        return;
    m_way->away.advance(milliseconds);
    m_way->opacity.advance(milliseconds);
    if (m_way->isRunning())
        setPlace(m_way->away.value(), std::clamp(m_way->opacity.value(), 0.0, 1.0));
    else
        settle(false);
}

// Where it belongs, and gone if it is not shown. A content that is shown anew while the one that
// went is still there is made anew.
void DatePickerSlide::settle(bool anew)
{
    const bool moved = m_way != nullptr;
    m_way.reset();
    const QPointer<DatePickerSlide> alive(this);
    setPlace(m_shown ? 0.0 : 1.0, m_shown ? 1.0 : 0.0);
    if (alive && anew && m_shown)
        setThere(false);
    if (alive) {
        m_mask.take();
        setThere(m_shown);
    }
    if (alive && moved)
        emit movingChanged();
}

void DatePickerSlide::setThere(bool there)
{
    if (m_there == there)
        return;
    m_there = there;
    emit thereChanged();
}

// Both are there before either is told
void DatePickerSlide::setPlace(qreal away, qreal opacity)
{
    const bool moved = m_away != away;
    const bool faded = m_opacity != opacity;
    m_away = away;
    m_opacity = opacity;
    const QPointer<DatePickerSlide> alive(this);
    if (moved)
        emit awayChanged();
    if (faded && alive)
        emit opacityChanged();
}

} // namespace Material3
