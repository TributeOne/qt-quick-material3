// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), the Flutter framework 3.47.9
// (https://github.com/flutter/flutter) and Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): see
// datepickerpages.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License. Copyright 2023 The Android Open Source Project. Used under the Apache
// License, Version 2.0. See THIRD_PARTY_NOTICES.md for both. The Qt integration and all changes
// are part of this project (BSD-3-Clause, see LICENSE).

#include "datepickerpages.h"

#include "gesture/pointervelocity.h"
#include "motion/easings.h"
#include "motion/itemseen.h"
#include "reveal/flickablescroll_p.h"
#include "spring/springs.h"
#include "tabs/tabpages.h"

#include <QtQml/QQmlContext>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlInfo>
#include <QtQuick/QQuickWindow>
#include <QtCore/QScopedValueRollback>
#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QTouchEvent>
#include <QtGui/QWheelEvent>
#include <QtCore/QCoreApplication>

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace Material3 {

static constexpr Cubic easeCurve { 0.25, 0.1, 0.25, 1.0 }; // flutter: animation/curves.dart:1522
// Part of a pixel, for what adds up to a whole page
static constexpr double nothing = 0.01;
static constexpr int firstPause = 500;
static constexpr int laterPause = 100;

// Over the months while they move by themselves: a press does not reach a day, and a finger holds
// them. The Flickable around still filters it, so a finger that goes on drags them.
class DatePickerPages::Shield : public QQuickItem
{
public:
    explicit Shield(DatePickerPages *pages) : m_pages(pages)
    {
        setParent(pages);
        setAcceptedMouseButtons(Qt::AllButtons);
        setAcceptTouchEvents(true);
        setZ(1);
    }

protected:
    // a mouse drags no page and holds none (flutter: widgets/scroll_configuration.dart:29-38)
    void mousePressEvent(QMouseEvent *event) override { event->accept(); }
    void touchEvent(QTouchEvent *event) override
    {
        event->accept();
        if (event->type() == QEvent::TouchBegin)
            m_pages->hold();
        else if (event->type() == QEvent::TouchEnd || event->type() == QEvent::TouchCancel)
            m_pages->letGo();
    }
    void touchUngrabEvent() override { m_pages->letGo(); }

private:
    DatePickerPages *m_pages;
};

// Over the pages, to hear of a touchpad before the Flickable does, which has the drag of two
// fingers too. It has no velocity for that one (Qt 6.11.3: qquickflickable.cpp:2136) and goes on
// with the system's momentum. The fingers' part goes through to it, with their velocity taken here;
// the momentum ends here. The phases that Qt sends are told in gesture/touchpadpan.h, whose item
// is for a pan that goes up and down and takes it from its begin, when nobody knows yet where it
// goes.
class DatePickerPages::Touchpad : public QQuickItem
{
public:
    explicit Touchpad(DatePickerPages *pages) : QQuickItem(pages), m_pages(pages) { setZ(1); }

    // The fingers that are down have no say any more until they lift
    void lose() { m_lost = m_state == State::Down; }

protected:
    void wheelEvent(QWheelEvent *event) override
    {
        const qint64 time = qint64(event->timestamp());
        const QPointF delta = event->pixelDelta();
        event->ignore();
        switch (event->phase()) {
        case Qt::NoScrollPhase:
            // a mouse wheel, which no finger holds
            return;
        case Qt::ScrollBegin:
            if (m_state == State::Lifted && !delta.isNull()) {
                // a momentum, or fingers that come down in the move: the next event tells
                m_begin.reset(event->clone());
                m_state = State::Unknown;
                event->accept();
                return;
            }
            m_state = State::Down;
            m_lost = false;
            m_pages->m_fingerLost = false;
            m_way = {};
            m_last = {};
            m_lastTime = time;
            m_velocity.press(time, 0.0);
            return;
        case Qt::ScrollUpdate:
            if (m_state == State::Unknown) {
                const std::unique_ptr<QWheelEvent> begin = std::move(m_begin);
                m_state = State::None;
                if (window())
                    QCoreApplication::sendEvent(window(), begin.get());
            }
            if (m_state != State::Down)
                return;
            if (m_lost) {
                event->accept();
                m_lastTime = time;
                return;
            }
            m_velocity.move(m_lastTime, m_way.x());
            m_way += delta;
            m_last = delta;
            m_lastTime = time;
            return;
        case Qt::ScrollMomentum:
            if (m_state == State::Down) {
                // the last update was its begin, and none of the fingers
                const bool dragged = m_pages->m_dragged || m_lost;
                m_way -= m_last;
                if (!dragged && std::abs(m_way.x()) <= std::abs(m_way.y()))
                    m_state = State::None;
                else
                    lift(event, m_lastTime);
            }
            if (m_state == State::None)
                return;
            m_state = State::Coasting;
            event->accept();
            return;
        case Qt::ScrollEnd:
            if (m_state == State::Down) {
                m_velocity.move(m_lastTime, m_way.x());
                m_state = m_pages->m_dragged || m_lost ? State::Lifted : State::None;
                m_pages->m_lifted = m_velocity.release(time);
                return;
            }
            // that of the momentum
            if (m_state == State::Coasting || m_state == State::Unknown)
                event->accept();
            m_state = State::None;
            return;
        }
    }

private:
    enum class State {
        None,
        // The fingers are down
        Down,
        // They have lifted without a momentum, which may come yet
        Lifted,
        // A begin with a way after that
        Unknown,
        // The momentum
        Coasting,
    };

    // The Flickable is told the end that Qt keeps back until the momentum has died out
    void lift(const QWheelEvent *event, qint64 time)
    {
        m_pages->m_lifted = m_velocity.release(time);
        QWheelEvent end(event->position(), event->globalPosition(), {}, {}, event->buttons(),
                        event->modifiers(), Qt::ScrollEnd, event->inverted(), event->source(),
                        event->pointingDevice());
        end.setTimestamp(event->timestamp());
        if (m_pages->m_view)
            QCoreApplication::sendEvent(m_pages->m_view, &end);
    }

    DatePickerPages *m_pages;
    State m_state = State::None;
    bool m_lost = false;
    PointerVelocity m_velocity;
    // The way of the fingers, and its last step with its time
    QPointF m_way;
    QPointF m_last;
    qint64 m_lastTime = 0;
    std::unique_ptr<QWheelEvent> m_begin;
};

DatePickerPages::DatePickerPages(QQuickItem *parent)
    : QQuickItem(parent), m_touchpad(new Touchpad(this))
{
    // the Flickable's too, before it hears them
    setFiltersChildMouseEvents(true);
}

DatePickerPages::~DatePickerPages()
{
    // what is in it goes after it, and tells that
    if (m_view)
        disconnect(m_view, nullptr, this, nullptr);
    if (m_dates)
        disconnect(m_dates, nullptr, this, nullptr);
    // The months go while there are pages to ask: their bindings run on where a parent in C++
    // deletes the picker
    const std::map<int, QPointer<QQuickItem>> months = std::exchange(m_months, {});
    for (const auto &[number, month] : months)
        delete month.data();
}

void DatePickerPages::setDates(CalendarDates *dates)
{
    if (m_dates == dates)
        return;
    if (m_dates)
        disconnect(m_dates, nullptr, this, nullptr);
    m_dates = dates;
    if (dates) {
        connect(dates, &CalendarDates::shownMonthChanged, this, &DatePickerPages::monthChanged);
        connect(dates, &CalendarDates::rangeChanged, this, &QQuickItem::polish);
    }
    polish();
    emit datesChanged();
}

void DatePickerPages::setView(QQuickItem *view)
{
    if (m_view == view)
        return;
    if (m_view)
        disconnect(m_view, nullptr, this, nullptr);
    m_scroll.reset();
    m_view = view;
    if (view) {
        // by name: Flickable's class is private
        connect(view, SIGNAL(draggingHorizontallyChanged()), this, SLOT(readMovement()));
        connect(view, SIGNAL(movingHorizontallyChanged()), this, SLOT(readMovement()));
        connect(view, SIGNAL(contentXChanged()), this, SLOT(viewMoved()));
    }
    polish();
    emit viewChanged();
}

void DatePickerPages::setMonthDelegate(QQmlComponent *delegate)
{
    if (m_delegate == delegate)
        return;
    m_delegate = delegate;
    polish();
    emit monthDelegateChanged();
}

void DatePickerPages::setDayDelegate(QQmlComponent *delegate)
{
    if (m_dayDelegate == delegate)
        return;
    m_dayDelegate = delegate;
    emit dayDelegateChanged();
}

void DatePickerPages::setWeekdayDelegate(QQmlComponent *delegate)
{
    if (m_weekdayDelegate == delegate)
        return;
    m_weekdayDelegate = delegate;
    emit weekdayDelegateChanged();
}

void DatePickerPages::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    // the months are to lie anew
    m_size = QSizeF();
    polish();
    emit mirroredChanged();
}

void DatePickerPages::setMacOS(bool macOS)
{
    if (m_macOS == macOS)
        return;
    m_macOS = macOS;
    emit macOSChanged();
}

// ------------------------------------------------------------------------- the places

// The first month is the rightmost one in a mirrored layout
double DatePickerPages::page() const
{
    const double page = m_view->property("contentX").toReal() / width();
    return m_mirrored ? m_count - 1 - page : page;
}

// Beyond the ends, where a finger may pull them, it is still the first or the last one
int DatePickerPages::nearest(double page) const
{
    return std::clamp(int(std::lround(page)), 0, std::max(0, m_count - 1));
}

double DatePickerPages::contentPlace(double page) const
{
    return (m_mirrored ? m_count - 1 - page : page) * width();
}

void DatePickerPages::write(double page)
{
    const QScopedValueRollback<bool> writing(m_writing, true);
    m_view->setProperty("contentX", contentPlace(page));
}

void DatePickerPages::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size()) {
        if (m_touchpad)
            m_touchpad->setSize(newGeometry.size());
        polish();
    }
}

void DatePickerPages::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickItem::itemChange(change, value);
    if (change == ItemVisibleHasChanged)
        polish();
}

void DatePickerPages::updatePolish()
{
    if (!canPlace())
        return;
    m_dates->keepInRange();
    if (isStale()) {
        // The way to a month ends there at once. The place of a finger is another month now.
        const int goal = m_goal >= 0 ? m_first + m_goal : 0;
        takeFromFinger();
        if (m_scroll)
            m_scroll->stop();
        m_goal = -1;
        m_first = first();
        m_count = count();
        m_size = size();
        {
            // The Flickable may move its content for its new size, and tells that
            const QScopedValueRollback<bool> writing(m_writing, true);
            m_view->setProperty("contentWidth", m_count * width());
            m_view->setProperty("contentHeight", height());
        }
        const QPointer<DatePickerPages> alive(this);
        if (goal)
            tell(goal);
        if (!alive || !canPlace())
            return;
        write(m_dates->shownMonth() - m_first);
    }
    place();
    readMoving();
    if (!m_moving)
        rest();
}

void DatePickerPages::place()
{
    if (!canPlace() || !m_count)
        return;
    const double at = page();
    if (isVisible()) {
        const double little = nothing / width();
        for (const double month : { std::floor(at + little), std::ceil(at - little) }) {
            if (month >= 0.0 && month < m_count)
                make(m_first + int(month));
        }
    }
    std::vector<QPointer<QQuickItem>> gone;
    const QPointer<DatePickerPages> alive(this);
    for (auto it = m_months.begin(); it != m_months.end();) {
        QQuickItem *month = it->second;
        const int index = it->first - m_first;
        // one that was made for the other end of a way of more than one month, too
        if (!month || index < 0 || index >= m_count || std::abs(index - at) >= 2.0) {
            gone.emplace_back(month);
            it = m_months.erase(it);
            continue;
        }
        month->setSize(size());
        const double x = (m_mirrored ? at - index : index - at) * width();
        month->setPosition(QPointF(std::abs(x) < nothing ? 0.0 : x, 0.0));
        ++it;
    }
    // Only what lies in the view is drawn, hears a finger, can have the focus and is told to
    // assistive technology. The one that comes is there before the focus leaves the one that goes.
    const std::map<int, QPointer<QQuickItem>> months = m_months;
    for (const bool visible : { true, false }) {
        for (const auto &[number, month] : months) {
            if (!month || (std::abs(month->x()) < width() - nothing) != visible)
                continue;
            if (!visible)
                keepFocus(month);
            if (month)
                month->setVisible(visible);
        }
        if (visible)
            followFocus();
        if (!alive)
            return;
    }
    for (const QPointer<QQuickItem> &month : std::as_const(gone)) {
        if (month)
            remove(month);
    }
}

QQuickItem *DatePickerPages::make(int month)
{
    const auto found = m_months.find(month);
    if (found != m_months.end() && found->second)
        return found->second;
    if (!m_delegate)
        return nullptr;
    QQmlContext *context = m_delegate->creationContext();
    QObject *object = m_delegate->beginCreate(context ? context : qmlContext(this));
    auto *made = qobject_cast<QQuickItem *>(object);
    if (!made) {
        qmlWarning(this, m_delegate->errors());
        delete object;
        return nullptr;
    }
    m_delegate->setInitialProperties(made, { { QStringLiteral("month"), month } });
    made->setParent(this);
    made->setVisible(false);
    made->setSize(size());
    // beside the Flickable's content, which it filters too
    made->setParentItem(m_view);
    m_months[month] = made;
    m_delegate->completeCreate();
    return made;
}

void DatePickerPages::remove(QQuickItem *month)
{
    keepFocus(month);
    month->setVisible(false);
    month->setParentItem(nullptr);
    // a day in it may be the one whose tap this is
    month->deleteLater();
}

QQuickItem *DatePickerPages::monthItem(int month) const
{
    const auto found = m_months.find(month);
    return found == m_months.end() ? nullptr : found->second.data();
}

// ------------------------------------------------------------------------- who has them

void DatePickerPages::turn(int months)
{
    if (!canPlace() || !m_count)
        return;
    if (isStale())
        updatePolish();
    m_dates->endWay();
    const int shown = m_dates->shownMonth() - m_first;
    if (shown + months < 0 || shown + months >= m_count)
        return;
    takeFromFinger();
    // From the page that is the nearest one now, not from the one an animation goes to (flutter:
    // widgets/page_view.dart, nextPage())
    goTo(std::clamp(nearest(page()) + months, 0, m_count - 1));
}

// The finger loses them, or the fingers on a touchpad
void DatePickerPages::takeFromFinger()
{
    if (!m_dragged)
        return;
    const QScopedValueRollback<bool> taking(m_taking, true);
    // The next lines end the movement alone: with the next move the Flickable drags on, from its
    // old place, and where it is told in the middle of a move it still says that it is dragged
    m_fingerLost = true;
    m_view->setProperty("interactive", false);
    m_view->setProperty("interactive", true);
    m_dragged = false;
    m_velocity = 0.0;
    if (m_touchpad)
        m_touchpad->lose();
    QMetaObject::invokeMethod(this, &DatePickerPages::endLostDrag, Qt::QueuedConnection);
}

// A Flickable that is stopped in the middle of a move, by who hears of the new month, sets itself
// to dragged again when that move goes on, and has let go of the finger: the end of the touch,
// which would tell it otherwise, does not come any more (Qt 6.11.3: qquickflickable.cpp:1422,
// 2976-2992). While it says so no animation can move it, and the next month would be there at
// once. The end of a scroll ends a drag whatever began it (qquickflickable.cpp:1732-1741).
void DatePickerPages::endLostDrag()
{
    if (!m_fingerLost || !m_view || !m_view->property("dragging").toBool())
        return;
    const QPointF middle(width() / 2, height() / 2);
    QWheelEvent end(middle, m_view->mapToGlobal(middle), {}, {}, Qt::NoButton, Qt::NoModifier,
                    Qt::ScrollEnd, false);
    QCoreApplication::sendEvent(m_view, &end);
}

bool DatePickerPages::childMouseEventFilter(QQuickItem *item, QEvent *event)
{
    switch (event->type()) {
    case QEvent::TouchBegin:
        m_fingerLost = false;
        break;
    case QEvent::TouchUpdate:
        // a Flickable drags on with any move it hears of (Qt 6.11.3: qquickflickable.cpp:1436-1440)
        if (m_fingerLost) {
            event->accept();
            return true;
        }
        break;
    default:
        break;
    }
    return QQuickItem::childMouseEventFilter(item, event);
}

bool DatePickerPages::isStale() const
{
    return m_size != size() || m_first != first() || m_count != count();
}

void DatePickerPages::goTo(int page)
{
    m_held = false;
    m_goal = page;
    if (!isVisible() || !scroll()->scrollTo(contentPlace(page), true))
        write(page);
    viewMoved();
}

FlickableScroll *DatePickerPages::scroll()
{
    if (!m_scroll) {
        m_scroll = std::make_unique<FlickableScroll>(m_view, Qt::Horizontal, scrollDuration,
                                                     easeCurve);
    }
    return m_scroll.get();
}

void DatePickerPages::readMovement()
{
    if (!canPlace())
        return;
    const bool dragged = !m_fingerLost && m_view->property("draggingHorizontally").toBool();
    if (dragged && !m_dragged) {
        m_goal = -1;
        m_velocity = 0.0;
        m_lifted.reset();
        if (m_scroll)
            m_scroll->stop();
        m_dates->endWay();
    } else if (!dragged && m_dragged && !m_taking) {
        const double velocity = m_lifted ? -*m_lifted
                                         : m_release.atRelease(m_view, Qt::Horizontal);
        m_velocity = m_mirrored ? -velocity : velocity;
        // Beyond an end the pages go back to it, whichever way the finger went: the half of a page
        // that a velocity adds does not reach the next one from there (flutter:
        // widgets/page_view.dart:590-598). Later, at the end, it would.
        const double at = page();
        if (at < 0.0 || at > m_count - 1)
            m_velocity = 0.0;
        m_lifted.reset();
    } else if (!dragged && m_goal >= 0 && m_view->property("movingHorizontally").toBool()) {
        // A mouse wheel has taken them on their way
        m_goal = -1;
        m_velocity = 0.0;
        if (m_scroll)
            m_scroll->stop();
        m_dates->endWay();
    }
    m_dragged = dragged;
    if (m_taking)
        return;
    readMoving();
    settle();
}

void DatePickerPages::readMoving()
{
    const bool byItself = m_goal >= 0 && !m_dragged;
    const bool moving = byItself || m_held || m_dragged
            || m_view->property("movingHorizontally").toBool();
    if (byItself && !m_shield) {
        m_shield = new Shield(this);
        m_shield->setParentItem(m_view);
    }
    if (m_shield) {
        m_shield->setSize(size());
        m_shield->setVisible(byItself || m_held);
    }
    if (m_moving == moving)
        return;
    m_moving = moving;
    if (moving)
        m_ahead.stop();
    emit movingChanged();
}

void DatePickerPages::hold()
{
    m_held = true;
    m_goal = -1;
    if (m_scroll)
        m_scroll->stop();
    m_dates->endWay();
    readMoving();
}

void DatePickerPages::letGo()
{
    if (!m_held)
        return;
    m_held = false;
    readMoving();
    settle();
}

// Nobody moves the pages any more: to a whole page
void DatePickerPages::settle()
{
    if (m_moving || !canPlace() || !m_count)
        return;
    if (isStale()) {
        polish();
        return;
    }
    const double at = page();
    // a page is chosen as in a TabBarView (flutter: widgets/page_view.dart:591-622)
    const double velocity = std::exchange(m_velocity, 0.0);
    const int goal = TabPages::pageToRestOn(at, velocity, m_count);
    if (std::abs(at - goal) * width() <= nothing) {
        rest();
        return;
    }
    m_goal = goal;
    // flutter: widgets/scroll_physics.dart:411-415, 815-816; K:767, 781
    const SpringDescription ofScrollers = m_macOS
            ? SpringDescription::withDampingRatio(0.3, 75.0, 1.3)
            : SpringDescription::withDampingRatio(0.5, 100.0, 1.1);
    const SpringDescription spring =
            Springs::expressiveSpring(this, Springs::DefaultEffects).value_or(ofScrollers);
    if (!scroll()->scrollTo(contentPlace(goal), spring, m_mirrored ? -velocity : velocity))
        m_goal = -1;
    readMoving();
}

void DatePickerPages::rest()
{
    m_dates->endWay();
    if (!isVisible() || !m_count || m_ahead.isActive())
        return;
    if (m_months.size() < size_t(std::min(3, m_count)))
        m_ahead.start(m_hasRested ? laterPause : firstPause, this);
    m_hasRested = true;
}

void DatePickerPages::viewMoved()
{
    if (m_writing || !canPlace() || !m_count)
        return;
    m_release.moved();
    // The place is none of a month before the pages lie for the new width or range
    if (isStale()) {
        polish();
        return;
    }
    const QPointer<DatePickerPages> alive(this);
    const double at = page();
    if (m_goal >= 0 && std::abs(at - m_goal) * width() <= nothing) {
        const int goal = std::exchange(m_goal, -1);
        if (m_scroll)
            m_scroll->stop();
        write(goal);
    }
    place();
    if (!alive)
        return;
    tell(m_first + nearest(at));
    if (!alive || !canPlace())
        return;
    const bool moved = m_moving;
    readMoving();
    if (moved && !m_moving)
        rest();
}

// The pages have come to a month. The app hears of it, and may show another one from there.
void DatePickerPages::tell(int month)
{
    const QPointer<DatePickerPages> alive(this);
    {
        const QScopedValueRollback<bool> turning(m_turning, true);
        m_dates->turnTo(month);
        if (!alive || !canPlace())
            return;
    }
    if (m_dates->shownMonth() != month)
        monthChanged();
}

// By somebody else than the pages: a year was chosen, the range is another one
void DatePickerPages::monthChanged()
{
    if (m_turning || !canPlace())
        return;
    takeFromFinger();
    m_goal = -1;
    if (m_scroll)
        m_scroll->stop();
    if (m_first == first() && m_count == count()) {
        write(m_dates->shownMonth() - m_first);
        place();
    }
    readMoving();
    polish();
}

void DatePickerPages::timerEvent(QTimerEvent *event)
{
    if (event->timerId() != m_ahead.timerId()) {
        QQuickItem::timerEvent(event);
        return;
    }
    m_ahead.stop();
    if (!m_moving && canPlace() && m_count && isSeen(this))
        prepareNext();
}

void DatePickerPages::prepareNext()
{
    const int shown = m_dates->shownMonth();
    for (const int month : { shown + 1, shown - 1 }) {
        if (month < m_first || month >= m_first + m_count || monthItem(month))
            continue;
        make(month);
        place();
        rest();
        return;
    }
}

// ------------------------------------------------------------------------- the keyboard

bool DatePickerPages::hasFocusInside() const
{
    const QQuickItem *focused = window() ? window()->activeFocusItem() : nullptr;
    return focused && (focused == this || isAncestorOf(focused));
}

void DatePickerPages::setTabDay(int day)
{
    if (m_tabDay == day)
        return;
    const QScopedValueRollback<bool> setting(m_settingTabDay, true);
    // A day that can be chosen no more hands the focus on as it was. A tap on another day of the
    // month takes the focus along and shows none; a month that is turned leaves it as it is, and a
    // key shows it
    const auto monthOf = [](int of) { return CalendarDays::monthOf(QDate::fromJulianDay(of)); };
    const bool tapped = day && m_tabDay && monthOf(day) == monthOf(m_tabDay) && m_dates
            && m_dates->allows(m_tabDay, m_dates->selectableDayPredicate());
    m_tabDay = day;
    if (m_keying) {
        m_showsFocus = true;
    } else if (hasFocusInside() && !hasActiveFocus()) {
        m_showsFocus = !tapped && window()->activeFocusItem()->property("visualFocus").toBool();
    }
    // The focus goes first: Qt lets no item that has it be a stop of the Tab key no more
    if (hasFocusInside() && !hasActiveFocus()) {
        followFocus();
        if (window()->activeFocusItem() != dayItem(m_tabDay))
            takeFocus();
    }
    emit tabDayChanged();
    followFocus();
}

QQuickItem *DatePickerPages::dayItem(int day) const
{
    QQuickItem *month =
            day ? monthItem(CalendarDays::monthOf(QDate::fromJulianDay(day))) : nullptr;
    QQuickItem *found = nullptr;
    if (month && month->isVisible()) {
        QMetaObject::invokeMethod(month, "dayItem", Q_RETURN_ARG(QQuickItem *, found),
                                  Q_ARG(int, day));
    }
    return found;
}

void DatePickerPages::followFocus()
{
    if (!hasFocusInside())
        return;
    QQuickItem *day = dayItem(m_tabDay);
    // one that is not enabled yet comes with dayEnabled()
    if (day && day->isEnabled() && !day->hasActiveFocus())
        day->forceActiveFocus(m_showsFocus ? Qt::TabFocusReason : Qt::MouseFocusReason);
}

void DatePickerPages::dayDisabled(QQuickItem *day, bool shown)
{
    if (!day->hasFocus() || !window())
        return;
    // Qt has taken it the active focus, which its scope has now; else that was somewhere else
    const QQuickItem *scope = day->parentItem();
    while (scope && !scope->isFocusScope() && scope != window()->contentItem())
        scope = scope->parentItem();
    if (!scope || window()->activeFocusItem() != scope)
        return;
    m_showsFocus = shown;
    takeFocus();
    followFocus();
}

void DatePickerPages::dayEnabled()
{
    if (hasActiveFocus())
        followFocus();
}

// The keys go on from there, and with the month to the same number (C:786-792, 867-879), also where
// an app or assistive technology has given it the focus. A day that took the place of one that can
// be chosen no more is what tabDay gives already, whose binding this is in: it is kept untold.
void DatePickerPages::dayFocused(int day)
{
    if (m_dates)
        m_dates->focusOn(day, !m_settingTabDay);
}

// For a month that goes: the focus of a day in it waits here for the next one
void DatePickerPages::keepFocus(const QQuickItem *of)
{
    const QQuickItem *focused = window() ? window()->activeFocusItem() : nullptr;
    if (focused && of->isAncestorOf(focused))
        takeFocus();
}

void DatePickerPages::takeFocus()
{
    // the Tab key goes on from what has the focus, if it is a stop of its own
    setActiveFocusOnTab(true);
    forceActiveFocus(Qt::OtherFocusReason);
}

void DatePickerPages::focusOutEvent(QFocusEvent *event)
{
    QQuickItem::focusOutEvent(event);
    setActiveFocusOnTab(false);
}

void DatePickerPages::keyPressEvent(QKeyEvent *event)
{
    int days = 0;
    // C:915-932
    switch (event->key()) {
    case Qt::Key_Left:
        days = m_mirrored ? 1 : -1;
        break;
    case Qt::Key_Right:
        days = m_mirrored ? -1 : 1;
        break;
    case Qt::Key_Up:
        days = -7;
        break;
    case Qt::Key_Down:
        days = 7;
        break;
    default:
        break;
    }
    if (!days || (event->modifiers() & ~Qt::KeypadModifier) || !canPlace() || !m_count) {
        QQuickItem::keyPressEvent(event);
        return;
    }
    // Also where there is no such day: the key is not for what is around the days
    event->accept();
    const int shown = m_dates->shownMonth();
    // From outside of a month in which no day can be chosen, and not from further out than beside
    // the range, which may begin or end in that month. The source has no way out of it: no day has
    // the focus then, and it asserts one (C:803-826, 867-879, 903).
    const int from = m_tabDay ? m_tabDay
            : days > 0
            ? std::max(CalendarDates::firstDayOf(shown), m_dates->firstDay()) - 1
            : std::min(CalendarDates::firstDayOf(shown + 1), m_dates->lastDay() + 1);
    {
        const QScopedValueRollback<bool> keying(m_keying, true);
        if (!m_dates->goBy(days, from))
            return;
    }
    // Back in the month that is shown the pages turn round, where the source's go on without the
    // focus (C:908-910)
    const int goal = CalendarDays::monthOf(QDate::fromJulianDay(m_dates->keyedDay())) - m_first;
    if (goal != (m_goal >= 0 ? m_goal : shown - m_first))
        goTo(goal);
}

} // namespace Material3
