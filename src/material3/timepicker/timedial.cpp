// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages) and the Flutter framework 3.47.9
// (https://github.com/flutter/flutter), see timedial.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the BSD
// 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive the way of its selector is derived from Material's library for Jetpack
// Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): its time picker
// (commonMain/androidx/compose/material3/TimePicker.kt). Copyright 2023 The Android Open
// Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md.
// The Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

#include "timedial.h"

#include "motion/easings.h"
#include "motion/itemseen.h"
#include "spring/springs.h"
#include "textfield/composedtext.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QMouseEvent>
#include <QtGui/QPointingDevice>
#include <QtGui/QStyleHints>
#include <QtGui/QTouchEvent>

#include <algorithm>
#include <cmath>

namespace Material3 {

static constexpr double pi = 3.14159265358979323846;
static constexpr double twoPi = 2 * pi; // T:47
static constexpr double innerOffset = 28.0; // _kTimePickerInnerDialOffset (T:51)
static constexpr double minRadius = 50.0; // _kTimePickerDialMinRadius (T:52)
static constexpr double padding = 28.0; // _kTimePickerDialPadding (T:53)

// flutter: gestures/constants.dart:65, 76, 106
static constexpr double touchSlop = 18.0;
static constexpr double panSlop = 36.0;
static constexpr double precisePanSlop = 2.0;

// Dart's % of two numbers: never below 0, whatever the sign of the divisor is
static double modulo(double a, double b)
{
    const double rest = std::fmod(a, b);
    return rest < 0.0 ? rest + std::abs(b) : rest;
}

// None with Material 3
static std::optional<SpringDescription> selectorSpring(const QQuickItem *dial)
{
    return Springs::expressiveSpring(dial, Springs::DefaultSpatial);
}

TimeDial::TimeDial(QQuickItem *parent) : QQuickItem(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton);
    setAcceptTouchEvents(true);
    m_spring.snapToEnd = true;
}

void TimeDial::setModel(TimePickerModel *model)
{
    if (m_model == model)
        return;
    if (m_model)
        disconnect(m_model, nullptr, this, nullptr);
    m_model = model;
    if (model) {
        connect(model, &TimePickerModel::selectedTimeChanged, this, &TimeDial::timeOrModeChanged);
        connect(model, &TimePickerModel::modeChanged, this, &TimeDial::timeOrModeChanged);
        // another number of numbers, or another ring for the hour
        connect(model, &TimePickerModel::formatChanged, this, &TimeDial::timeOrModeChanged);
        connect(model, &TimePickerModel::begunAgain, this, &TimeDial::beginAgain);
    }
    settle();
    emit modelChanged();
}

void TimeDial::componentComplete()
{
    QQuickItem::componentComplete();
    settle();
}

void TimeDial::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() == oldGeometry.size())
        return;
    emit layoutChanged();
    emit selectorChanged();
}

// -------------------------------------------------------------------------- the sizes

double TimeDial::dialRadius() const
{
    return std::max(std::min(width(), height()) / 2, minRadius + selectorRadius);
}

double TimeDial::numberRadius() const
{
    return std::max(dialRadius() - padding, minRadius);
}

double TimeDial::innerNumberRadius() const
{
    return std::max(numberRadius() - innerOffset, 0.0);
}

// handleRadius (T:1055-1059); only the hours of a day have a second ring (T:3041-3046)
double TimeDial::selectorDistance() const
{
    const bool inner = hasTwoRings() && m_ring < 0.5;
    return std::max(inner ? innerNumberRadius() : numberRadius(), minRadius);
}

QPointF TimeDial::at(double theta, double distance) const
{
    return middle() + QPointF(distance * std::cos(theta), -distance * std::sin(theta));
}

double TimeDial::handAngle() const
{
    return -m_theta * 180.0 / pi;
}

QPointF TimeDial::numberPlace(int index, int count) const
{
    if (count < 1)
        count = m_model ? int(m_model->numbers().size()) : 0;
    const bool two = count == TimeOfDay::hoursPerDay;
    const int around = two ? TimeOfDay::hoursPerPeriod : count;
    if (index < 0 || index >= count)
        return middle();
    const double angle = pi / 2 - (index % around) * twoPi / around;
    return at(angle, two && index >= around ? innerNumberRadius() : numberRadius());
}

// The comment of the source: the numbers were found by trying, and between 0.1 and 0.45 the
// selector is over no label (T:1101-1108). With 24 numbers the step is that of 24 around the circle
// and not of the twelve of a ring, as there.
bool TimeDial::isBetweenNumbers() const
{
    const qsizetype count = m_model ? m_model->numbers().size() : 0;
    if (count == 0)
        return false;
    const double rest = modulo(m_theta, -twoPi / double(count));
    return rest > 0.1 && rest < 0.45;
}

int TimeDial::coveredNumber() const
{
    const int count = m_model ? int(m_model->numbers().size()) : 0;
    const QPointF selector = this->selector();
    int nearest = -1;
    double least = selectorRadius;
    for (int i = 0; i < count; ++i) {
        const QPointF way = numberPlace(i, count) - selector;
        const double distance = std::hypot(way.x(), way.y());
        if (distance < least) {
            nearest = i;
            least = distance;
        }
    }
    return nearest;
}

// ---------------------------------------------------------------------- times and angles

bool TimeDial::hasTwoRings() const
{
    return m_model && m_model->mode() == TimePickerModel::Hour && !m_model->isTwelveHour();
}

// _getRadiusForTime (T:1248-1258)
double TimeDial::ringOf(const TimeOfDay &time) const
{
    return hasTwoRings() && time.hour() >= TimeOfDay::hoursPerPeriod ? 0.0 : 1.0;
}

// _getThetaForTime (T:1260-1271)
double TimeDial::thetaOf(const TimeOfDay &time) const
{
    const bool hour = m_model->mode() == TimePickerModel::Hour;
    const double all = hour ? TimeOfDay::hoursPerPeriod : TimeOfDay::minutesPerHour;
    const double fraction = modulo((hour ? time.hour() : time.minute()) / all, all);
    return modulo(pi / 2 - fraction * twoPi, twoPi);
}

// _getTimeForTheta (T:1273-1299)
TimeOfDay TimeDial::timeAt(double theta, double ring, bool roundMinutes) const
{
    const TimeOfDay selected = m_model->selectedTime();
    const double fraction = modulo(0.25 - modulo(theta, twoPi) / twoPi, 1.0);
    if (m_model->mode() == TimePickerModel::Minute) {
        constexpr int all = TimeOfDay::minutesPerHour;
        int minute = int(std::lround(fraction * all)) % all;
        if (roundMinutes)
            minute = (minute + 2) / 5 * 5 % all;
        return { selected.hour(), minute };
    }
    constexpr int all = TimeOfDay::hoursPerPeriod;
    const int hour = int(std::lround(fraction * all)) % all;
    const bool later = m_model->isTwelveHour() ? selected.isPm() : ring < 0.5;
    return { hour + (later ? all : 0), selected.minute() };
}

// ------------------------------------------------------------------------- the motion

// Without a way to it
void TimeDial::place(double theta, double ring)
{
    m_animation.setValue(1.0);
    m_spring.setValue(theta);
    m_theta = theta;
    m_ring = ring;
    emit selectorChanged();
}

void TimeDial::settle()
{
    if (m_model && isComponentComplete())
        place(thetaOf(m_model->selectedTime()), ringOf(m_model->selectedTime()));
}

// After reset(), also one from a handler of the app in the middle of a tap or a drag: what the
// fingers that are down do counts no more
void TimeDial::beginAgain()
{
    ++m_begun;
    m_fingers.clear();
    m_state = State::Idle;
    keepGrab(false);
    settle();
}

double TimeDial::currentTheta() const
{
    // standardEasing (T:1167), Curves.fastOutSlowIn (curves.dart:22), which is legacy here
    return m_from + (m_to - m_from) * Easings::legacy.transform(m_animation.value);
}

// didUpdateWidget (T:1189-1198)
void TimeDial::timeOrModeChanged()
{
    if (m_state == State::Dragging)
        // the numbers may be others
        emit selectorChanged();
    else if (m_model && isComponentComplete())
        goToTime();
}

// _animateTo (T:1211-1246). The ring has no way: its tween begins at its end there too, since the
// nearest of the value and of both ends to one of the ends is that end.
void TimeDial::goToTime()
{
    const TimeOfDay time = m_model->selectedTime();
    const double theta = thetaOf(time);
    const double ring = ringOf(time);
    if (!isSeen(this)) {
        place(theta, ring);
        return;
    }
    const std::optional<SpringDescription> spring = selectorSpring(this);
    if (spring || m_spring.isRunning()) {
        springTo(theta, ring, spring);
        return;
    }
    const auto nearest = [theta](double a, double b) {
        return std::abs(theta - a) < std::abs(theta - b) ? a : b;
    };
    m_from = nearest(nearest(m_theta, m_theta + twoPi), m_theta - twoPi);
    m_to = theta;
    m_ring = ring;
    m_theta = m_from;
    m_animation.setValue(0.0);
    m_animation.run(true);
    MotionClock::run(this);
    emit selectorChanged();
}

// animateToCurrent(), isUpdated() and endValueForAnimation() of compose material3:
// TimePicker.kt:1741-1788. The way that is left goes from -pi, which counts, to pi, which does not: the
// angles there run with the clock. The way before is cancelled first, which leaves no velocity
// (buttons/cornershapemotion.h says why).
void TimeDial::springTo(double theta, double ring, const std::optional<SpringDescription> &spring)
{
    m_ring = ring;
    const double way = modulo(theta - m_theta + pi, twoPi) - pi;
    const double left = modulo(theta - m_spring.target() + pi, twoPi) - pi;
    const bool thither = m_spring.isRunning() && std::abs(left) < 1e-9;
    if (!thither && std::abs(way) < 1e-9) {
        place(theta, ring);
        return;
    }
    if (!thither) {
        m_animation.setValue(1.0);
        if (spring)
            m_spring.spring = *spring;
        m_spring.setValue(m_theta);
        // half a turn is -pi or pi here, by the rounding of the angles
        m_spring.animateTo(m_theta + (std::abs(way) > pi - 1e-9 ? pi : way), 0.0);
        MotionClock::run(this);
    }
    emit selectorChanged();
}

void TimeDial::advance(double milliseconds)
{
    if (m_spring.isRunning()) {
        m_spring.advance(milliseconds);
        m_theta = m_spring.isRunning() ? m_spring.value() : modulo(m_spring.target(), twoPi);
        emit selectorChanged();
        return;
    }
    if (!m_animation.running)
        return;
    m_animation.advance(milliseconds);
    m_theta = currentTheta();
    emit selectorChanged();
}

// ------------------------------------------------------------------------- the input

// The scrollers around that have more than they show and so take part in the source's arena
// (flutter: widgets/scroll_physics.dart:218-227, widgets/scrollable.dart:776-787)
TimeDial::Scrollers TimeDial::scrollers() const
{
    Scrollers found;
    for (const QQuickItem *item = parentItem(); item; item = item->parentItem()) {
        // by name: Flickable's class is private
        if (!item->inherits("QQuickFlickable") || !item->property("interactive").toBool())
            continue;
        found.upAndDown = found.upAndDown
                || item->property("contentHeight").toReal() > item->height();
        found.sideways = found.sideways || item->property("contentWidth").toReal() > item->width();
    }
    return found;
}

// Of the event that brings the press: that of a pen comes as a mouse's
void TimeDial::keepGrab(bool keep)
{
    if (m_mouse)
        setKeepMouseGrab(keep);
    else
        setKeepTouchGrab(keep);
}

void TimeDial::press(int id, const QPointF &place, bool precise)
{
    m_fingers.push_back({ id, place });
    m_active = id;
    if (m_state != State::Idle)
        return;
    m_state = State::Pressed;
    m_first = id;
    m_start = place;
    m_place = place;
    m_way = 0.0;
    m_isTap = true;
    m_tapped = false;
    m_precise = precise;
    // a finger and a pen scroll, a mouse does not (flutter: widgets/scroll_configuration.dart:29-38)
    m_scrollers = precise ? Scrollers() : scrollers();
    // before a scroller around hears of the first move
    keepGrab(precise);
}

void TimeDial::move(const std::vector<Finger> &fingers)
{
    QPointF all;
    QPointF active;
    double way = 0.0;
    for (const Finger &moved : fingers) {
        const auto known = std::find_if(m_fingers.begin(), m_fingers.end(),
                                        [&](const Finger &one) { return one.id == moved.id; });
        if (known == m_fingers.end())
            continue;
        const QPointF by = moved.place - known->place;
        known->place = moved.place;
        all += by;
        way += std::hypot(by.x(), by.y());
        if (moved.id == m_active)
            active = by;
    }
    if (way == 0.0 || m_state == State::Idle)
        return;
    if (m_state == State::Dragging) {
        const QPointF by = m_averages ? all / double(m_fingers.size()) : active;
        if (by.isNull())
            return;
        m_place += by;
        follow();
        return;
    }
    // Until the drag begins every finger counts (D:688-711)
    m_place += all;
    m_way += way;
    const auto first = std::find_if(m_fingers.cbegin(), m_fingers.cend(),
                                    [this](const Finger &one) { return one.id == m_first; });
    const QPointF from = first == m_fingers.cend() ? QPointF() : first->place - m_start;
    const double distance = std::hypot(from.x(), from.y());
    if (distance > touchSlop)
        m_isTap = false;
    const bool alone = !m_isTap && !m_tapped && !m_scrollers.any() && !m_precise;
    if (alone || m_way > (m_precise ? precisePanSlop : panSlop)) {
        beginDrag();
        return;
    }
    if (!m_scrollers.any() || distance <= QGuiApplication::styleHints()->startDragDistance())
        return;
    // Half of the way: 18 along the scroller by the time the way is 36
    keepGrab((!m_scrollers.upAndDown || std::abs(from.y()) <= distance / 2)
             && (!m_scrollers.sideways || std::abs(from.x()) <= distance / 2));
}

void TimeDial::beginDrag()
{
    m_isTap = false;
    // all fingers are the drag's now, in the order they came (D:738-745)
    m_active = m_fingers.back().id;
    keepGrab(true);
    const QPointer<TimeDial> alive(this);
    ComposedText::commit();
    // An app that hears of the text may have taken the picker away, hidden it or begun again, which
    // ends the press
    if (!alive || m_state != State::Pressed)
        return;
    if (!isThere()) {
        cancel();
        return;
    }
    m_state = State::Dragging;
    follow();
}

bool TimeDial::isThere() const
{
    return window() && isVisible() && isEnabled();
}

void TimeDial::dragTo(const QPointF &place)
{
    m_state = State::Dragging;
    m_place = place;
    follow();
}

// _updateThetaForPan and _notifyOnChangedIfNeeded (T:1301-1340)
void TimeDial::follow()
{
    const QPointF offset = m_place - middle();
    const double inner = std::min(width(), height()) / 2 - padding - innerOffset;
    const double theta = modulo(std::atan2(offset.x(), offset.y()) - pi / 2, twoPi);
    const double ring = std::clamp((std::hypot(offset.x(), offset.y()) - inner) / innerOffset, 0.0,
                                   1.0);
    const QPointer<TimeDial> alive(this);
    place(theta, ring);
    if (alive && m_model)
        m_model->choose(timeAt(theta, ring, false));
}

// _handleTapUp (T:1375-1395)
void TimeDial::tap(const QPointF &place)
{
    if (!m_model)
        return;
    const QPointer<TimeDial> alive(this);
    const int begun = m_begun;
    const bool wasThere = isThere();
    ComposedText::commit();
    // as in beginDrag()
    if (!alive || !m_model || m_begun != begun || (wasThere && !isThere()))
        return;
    const QPointF offset = place - middle();
    const double inner = std::min(width(), height()) / 2 - padding - innerOffset;
    const double finger = modulo(std::atan2(offset.x(), offset.y()) - pi / 2, twoPi);
    const double ring = std::clamp((std::hypot(offset.x(), offset.y()) - inner) / innerOffset, 0.0,
                                   1.0);
    const TimeOfDay time = timeAt(finger, ring, true);
    const int mode = m_model->mode();
    // The selector is on the number at once, and goes to the minutes from there (T:1327-1335). With
    // Material 3 Expressive a spring takes it to a minute (K:1912-1927). To an hour one does there
    // too, and the minutes wait for it; here they come at once, so that way begins at the hour.
    const std::optional<SpringDescription> spring =
            mode == TimePickerModel::Minute && isSeen(this) ? selectorSpring(this) : std::nullopt;
    if (spring)
        springTo(thetaOf(time), ring, *spring);
    else
        this->place(thetaOf(time), ring);
    if (alive && m_model)
        m_model->choose(time);
    // Not where the app has begun again or gone to the other one when it was told
    if (alive && m_model && m_begun == begun && m_model->mode() == mode)
        chosen();
}

// At the end of a tap and of a drag: on to the minutes (T:1363-1373, 1382-1390, 3023-3027),
// and to the place of the time that is chosen
void TimeDial::chosen()
{
    if (!m_model)
        return;
    const QPointer<TimeDial> alive(this);
    if (m_model->mode() == TimePickerModel::Hour)
        m_model->setMode(TimePickerModel::Minute);
    else
        goToTime();
}

void TimeDial::release(int id)
{
    const auto known = std::find_if(m_fingers.cbegin(), m_fingers.cend(),
                                    [id](const Finger &one) { return one.id == id; });
    if (known == m_fingers.cend())
        return;
    const QPointF place = known->place;
    m_fingers.erase(known);
    // D:780-783
    if (m_active == id)
        m_active = m_fingers.empty() ? -1 : m_fingers.front().id;
    const bool isTap = m_state == State::Pressed && m_isTap && id == m_first;
    if (!m_fingers.empty()) {
        if (isTap) {
            // The others may still drag, from the place of this one and after the whole way of 36
            m_isTap = false;
            m_tapped = true;
            m_first = -1;
            tap(place);
        }
        return;
    }
    const State ended = m_state;
    m_state = State::Idle;
    keepGrab(false);
    if (isTap)
        tap(place);
    else if (ended == State::Dragging)
        chosen();
}

// The press is taken away. A drag ends with it as with a release (D:724-726, 752-770)
void TimeDial::cancel()
{
    const State ended = m_state;
    m_fingers.clear();
    m_state = State::Idle;
    keepGrab(false);
    if (ended == State::Dragging)
        chosen();
}

void TimeDial::mousePressEvent(QMouseEvent *event)
{
    if (m_state != State::Idle) {
        event->ignore();
        return;
    }
    m_mouse = true;
    // a pen has the distances of a finger, with either end (flutter: gestures/events.dart:2552-2577)
    const QPointingDevice::PointerType pointer = event->pointerType();
    press(0, event->position(),
          pointer != QPointingDevice::PointerType::Pen
                  && pointer != QPointingDevice::PointerType::Eraser);
    event->accept();
}

void TimeDial::mouseMoveEvent(QMouseEvent *event)
{
    if (m_mouse)
        move({ { 0, event->position() } });
}

void TimeDial::mouseReleaseEvent(QMouseEvent *event)
{
    if (!m_mouse)
        return;
    const QPointer<TimeDial> alive(this);
    move({ { 0, event->position() } });
    if (alive)
        release(0);
    if (alive)
        m_mouse = false;
}

// Comes beside the second press, which counts as every other
void TimeDial::mouseDoubleClickEvent(QMouseEvent *event)
{
    event->accept();
}

void TimeDial::mouseUngrabEvent()
{
    if (!m_mouse)
        return;
    const QPointer<TimeDial> alive(this);
    cancel();
    if (alive)
        m_mouse = false;
}

void TimeDial::touchEvent(QTouchEvent *event)
{
    if (m_mouse) {
        event->ignore();
        return;
    }
    if (event->type() == QEvent::TouchCancel) {
        cancel();
        return;
    }
    event->accept();
    const QPointer<TimeDial> alive(this);
    std::vector<Finger> moved;
    for (const QEventPoint &point : event->points()) {
        if (point.state() == QEventPoint::Updated || point.state() == QEventPoint::Released)
            moved.push_back({ point.id(), point.position() });
    }
    if (!moved.empty())
        move(moved);
    for (const QEventPoint &point : event->points()) {
        if (!alive)
            return;
        if (point.state() == QEventPoint::Pressed)
            press(point.id(), point.position(), false);
        else if (point.state() == QEventPoint::Released)
            release(point.id());
    }
}

void TimeDial::touchUngrabEvent()
{
    if (!m_mouse)
        cancel();
}

} // namespace Material3
