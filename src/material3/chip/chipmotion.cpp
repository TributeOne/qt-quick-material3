// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and from the Flutter framework, see chipmotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "chipmotion.h"

#include <algorithm>

namespace Material3 {

// Interval(begin, 1.0, curve: Curves.fastOutSlowIn): the curve over the part of the way from
// begin on, its ends themselves (flutter: animation/curves.dart:176-187)
static double interval(double value, double begin)
{
    const double t = std::clamp((value - begin) / (1.0 - begin), 0.0, 1.0);
    if (t == 0.0 || t == 1.0)
        return t;
    return ChipMotion::fastOutSlowIn.transform(t);
}

double ChipMotion::curveAt(double value)
{
    return fastOutSlowIn.transform(value);
}

// chip.dart:1042-1052
double ChipMotion::checkmarkAt(double value, bool reverseCurve)
{
    const double share = (reverseCurve ? checkmarkReverseDuration : checkmarkDuration)
            / selectDuration;
    return interval(value, 1.0 - share);
}

// chip.dart:1046-1047, 1057-1061
double ChipMotion::avatarDrawerAt(double value, bool reverseCurve)
{
    if (!reverseCurve)
        return fastOutSlowIn.transform(value);
    return interval(value, 1.0 - reverseDrawerDuration / selectDuration);
}

// CurvedAnimation(curve: switchInCurve, reverseCurve: switchOutCurve) (flutter:
// widgets/animated_switcher.dart:317-321) with chip.dart:1441
double ChipMotion::deleteIconFadeAt(double value, bool reverseCurve)
{
    return reverseCurve ? value : fastOutSlowIn.transform(value);
}

// ColorTween(begin: color.withAlpha(_kDisabledAlpha), end: color) of the enable animation
// (chip.dart:2097-2100)
double ChipMotion::contentOpacityAt(double value)
{
    const double disabled = disabledAlpha / 255.0;
    return disabled + (1.0 - disabled) * fastOutSlowIn.transform(value);
}

ChipMotion::ChipMotion(QObject *parent) : QObject(parent) { }

ChipMotion::~ChipMotion() = default;

// initState (chip.dart:1014-1038)
void ChipMotion::componentComplete()
{
    m_select.setValue(m_selected ? 1.0 : 0.0);
    m_avatarDrawer.setValue(m_hasAvatar || m_selected ? 1.0 : 0.0);
    m_deleteDrawer.setValue(m_deletable ? 1.0 : 0.0);
    // the first child of an AnimatedSwitcher is there at once (flutter:
    // widgets/animated_switcher.dart:331-333)
    m_deleteFade.setValue(m_deletable ? 1.0 : 0.0);
    m_enable.setValue(m_enabled ? 1.0 : 0.0);
    m_complete = true;
    emit changed();
}

void ChipMotion::changeInput()
{
    if (m_complete) {
        if (isRunning())
            MotionClock::run(this);
        emit changed();
    }
    emit inputsChanged();
}

// didUpdateWidget (chip.dart:1210-1228)
void ChipMotion::setSelected(bool selected)
{
    if (m_selected == selected)
        return;
    m_selected = selected;
    if (m_complete) {
        m_avatarDrawer.run(m_hasAvatar || m_selected);
        m_select.run(m_selected);
    }
    changeInput();
}

// chip.dart:1210-1218
void ChipMotion::setHasAvatar(bool hasAvatar)
{
    if (m_hasAvatar == hasAvatar)
        return;
    m_hasAvatar = hasAvatar;
    if (m_complete)
        m_avatarDrawer.run(m_hasAvatar || m_selected);
    changeInput();
}

// chip.dart:1229-1237, and the AnimatedSwitcher, whose child comes or goes with it (flutter:
// widgets/animated_switcher.dart:305, 329)
void ChipMotion::setDeletable(bool deletable)
{
    if (m_deletable == deletable)
        return;
    m_deletable = deletable;
    if (m_complete) {
        m_deleteDrawer.run(m_deletable);
        m_deleteFade.run(m_deletable);
    }
    changeInput();
}

// chip.dart:1200-1209
void ChipMotion::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    if (m_complete)
        m_enable.run(m_enabled);
    changeInput();
}

bool ChipMotion::isCheckmarkDrawn() const
{
    return m_select.status != AnimationController::Dismissed;
}

qreal ChipMotion::checkmarkValue() const
{
    return checkmarkAt(m_select.value, m_select.usesReverseCurve());
}

// chip.dart:2123-2125: the whole check mark while the selection runs back
qreal ChipMotion::checkmarkProgress() const
{
    return m_select.status == AnimationController::Reverse ? 1.0 : checkmarkValue();
}

// chip.dart:2113-2117: ColorTween(begin: Colors.transparent, end: paintColor) of the value
// while the selection runs back
qreal ChipMotion::checkmarkFade() const
{
    return m_select.status == AnimationController::Reverse ? checkmarkValue() : 1.0;
}

qreal ChipMotion::avatarDrawer() const
{
    return avatarDrawerAt(m_avatarDrawer.value, m_avatarDrawer.usesReverseCurve());
}

qreal ChipMotion::deleteDrawer() const
{
    return curveAt(m_deleteDrawer.value);
}

bool ChipMotion::isDeleteIconShown() const
{
    return m_deleteDrawer.status != AnimationController::Dismissed;
}

qreal ChipMotion::deleteIconOpacity() const
{
    return deleteIconFadeAt(m_deleteFade.value, m_deleteFade.usesReverseCurve());
}

qreal ChipMotion::contentOpacity() const
{
    return contentOpacityAt(m_enable.value);
}

void ChipMotion::advance(double milliseconds)
{
    m_select.advance(milliseconds);
    m_avatarDrawer.advance(milliseconds);
    m_deleteDrawer.advance(milliseconds);
    m_deleteFade.advance(milliseconds);
    m_enable.advance(milliseconds);
    emit changed();
}

bool ChipMotion::isRunning() const
{
    return m_select.running || m_avatarDrawer.running || m_deleteDrawer.running
            || m_deleteFade.running || m_enable.running;
}

} // namespace Material3
