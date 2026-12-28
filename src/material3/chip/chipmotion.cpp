// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and from the Flutter framework, see chipmotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: which springs move the slots of a chip, from Material's library
// for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/Chip.kt), and from Compose Animation 1.12.0
// (commonMain/androidx/compose/animation/EnterExitTransition.kt), see chipmotion.h. Copyright
// 2022 The Android Open Source Project. Copyright 2020 The Android Open Source Project. Used
// under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and
// all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: as in chipmotion.h.

#include "chipmotion.h"

#include "spring/springs.h"

#include <algorithm>
#include <optional>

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

ChipMotion::Slot::Slot(double width, double fade)
    : width(SpringDescription(), width)
    , fade(SpringDescription(), fade)
{
    this->width.snapToEnd = true;
    this->fade.snapToEnd = true;
}

// AnimatedVisibility of a slot (CC:3453-3498) with the specs of a selectable chip
// (CC:3280-3283). A slot that goes there already goes on: Compose's transition has the same
// target then.
void ChipMotion::Slot::run(Theme::MotionScheme scheme, bool open)
{
    const double target = open ? 1.0 : 0.0;
    if (width.target() == target && fade.target() == target)
        return;
    // expandSpec and shrinkSpec (CC:3282-3283)
    width.spring = Springs::spring(scheme, open ? Springs::FastSpatial : Springs::DefaultEffects);
    // fadeInSpec and fadeOutSpec (CC:3280-3281)
    fade.spring = Springs::spring(scheme, open ? Springs::SlowEffects : Springs::FastEffects);
    width.animateTo(target);
    fade.animateTo(target);
}

void ChipMotion::Slot::advance(double milliseconds)
{
    width.advance(milliseconds);
    fade.advance(milliseconds);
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

bool ChipMotion::prepareSprings(Theme::MotionScheme *scheme)
{
    const std::optional<Theme::MotionScheme> asked =
            m_selectable ? Springs::expressiveScheme(this) : std::nullopt;
    if (!asked) {
        // A way that began with springs ends with them, under the scheme they began with:
        // the level of Material 3 takes the chip at rest
        if (m_springs && (m_springs->avatar.isRunning() || m_springs->deleteIcon.isRunning())) {
            *scheme = m_springs->scheme;
            return true;
        }
        m_springs.reset();
        return false;
    }
    *scheme = *asked;
    if (!m_springs) {
        // from what is shown: the drawers and the delete icon's fade of the other level
        m_springs.reset(new SlotSprings {
                { avatarDrawer(), m_avatarDrawer.value > 0.0 ? 1.0 : 0.0 },
                { deleteDrawer(), deleteIconOpacity() } });
        // A slot that was on its way with the other level goes on to its end, from rest: it
        // is the springs' from now on, also when what changes now is not its own
        m_springs->avatar.run(*asked, m_hasAvatar || m_selected);
        m_springs->deleteIcon.run(*asked, m_deletable);
    }
    m_springs->scheme = *asked;
    return true;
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

// Asked at the next way, as the level of the theme is
void ChipMotion::setSelectable(bool selectable)
{
    if (m_selectable == selectable)
        return;
    m_selectable = selectable;
    changeInput();
}

// didUpdateWidget (chip.dart:1210-1228)
void ChipMotion::setSelected(bool selected)
{
    if (m_selected == selected)
        return;
    Theme::MotionScheme scheme = Theme::ExpressiveMotion;
    const bool sprung = m_complete && prepareSprings(&scheme);
    m_selected = selected;
    if (m_complete) {
        m_avatarDrawer.run(m_hasAvatar || m_selected);
        m_select.run(m_selected);
        if (sprung)
            m_springs->avatar.run(scheme, m_hasAvatar || m_selected); // CC:3454
    }
    changeInput();
}

// chip.dart:1210-1218
void ChipMotion::setHasAvatar(bool hasAvatar)
{
    if (m_hasAvatar == hasAvatar)
        return;
    Theme::MotionScheme scheme = Theme::ExpressiveMotion;
    const bool sprung = m_complete && prepareSprings(&scheme);
    m_hasAvatar = hasAvatar;
    if (m_complete) {
        m_avatarDrawer.run(m_hasAvatar || m_selected);
        if (sprung)
            m_springs->avatar.run(scheme, m_hasAvatar || m_selected); // CC:3454
    }
    changeInput();
}

// chip.dart:1229-1237, and the AnimatedSwitcher, whose child comes or goes with it (flutter:
// widgets/animated_switcher.dart:305, 329)
void ChipMotion::setDeletable(bool deletable)
{
    if (m_deletable == deletable)
        return;
    Theme::MotionScheme scheme = Theme::ExpressiveMotion;
    const bool sprung = m_complete && prepareSprings(&scheme);
    m_deletable = deletable;
    if (m_complete) {
        m_deleteDrawer.run(m_deletable);
        m_deleteFade.run(m_deletable);
        if (sprung)
            m_springs->deleteIcon.run(scheme, m_deletable); // CC:3488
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
    if (m_springs) // EE:1376
        return std::max(0.0, m_springs->avatar.width.value());
    return avatarDrawerAt(m_avatarDrawer.value, m_avatarDrawer.usesReverseCurve());
}

qreal ChipMotion::deleteDrawer() const
{
    if (m_springs) // EE:1376
        return std::max(0.0, m_springs->deleteIcon.width.value());
    return curveAt(m_deleteDrawer.value);
}

bool ChipMotion::isDeleteIconShown() const
{
    // until the exit of its AnimatedVisibility is over (CC:3487-3499)
    if (m_springs) {
        const Slot &slot = m_springs->deleteIcon;
        return m_deletable || slot.isRunning() || slot.width.value() > 0.0
                || slot.fade.value() > 0.0;
    }
    return m_deleteDrawer.status != AnimationController::Dismissed;
}

qreal ChipMotion::deleteIconOpacity() const
{
    if (m_springs)
        return std::clamp(m_springs->deleteIcon.fade.value(), 0.0, 1.0);
    return deleteIconFadeAt(m_deleteFade.value, m_deleteFade.usesReverseCurve());
}

qreal ChipMotion::contentOpacity() const
{
    return contentOpacityAt(m_enable.value);
}

qreal ChipMotion::leadingOpacity() const
{
    if (m_springs)
        return contentOpacity() * std::clamp(m_springs->avatar.fade.value(), 0.0, 1.0);
    return contentOpacity();
}

void ChipMotion::advance(double milliseconds)
{
    if (m_springs) {
        m_springs->avatar.advance(milliseconds);
        m_springs->deleteIcon.advance(milliseconds);
    }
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
            || m_deleteFade.running || m_enable.running
            || (m_springs && (m_springs->avatar.isRunning() || m_springs->deleteIcon.isRunning()));
}

} // namespace Material3
