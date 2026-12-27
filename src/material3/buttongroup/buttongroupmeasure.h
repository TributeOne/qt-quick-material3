// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the measure
// policy of its ButtonGroup and what a pressed child of it does
// (commonMain/androidx/compose/material3/ButtonGroup.kt), and from Compose Animation Core
// 1.12.0: what is left of the velocity of a way that is cancelled
// (commonMain/androidx/compose/animation/core/Animatable.kt). Copyright 2024 The Android Open
// Source Project. Copyright 2019 The Android Open Source Project. Used under the Apache
// License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: BG is compose material3: ButtonGroup.kt.

#pragma once

#include "spring/springcontroller.h"

#include <QtCore/QList>

#include <limits>

namespace Material3 {

// Where the children of a button group stand, as a function, and nothing an app uses: the
// origin's ButtonGroupMeasurePolicy (BG:554-811).
//
// - A child without a weight is as wide as it asks to be (BG:587-608); the children with
//   one share what those leave of the group's width, by their weights (BG:610-671), the
//   last of them taking what the others leave, so that they fill it exactly and none of
//   them is ever left out for the rounding of a share (BG:629-652). A group without a width
//   of its own has nothing to share.
// - What does not fit into a group with a width of its own is left out from the first child
//   on that has no room, and the room of the overflow indicator is taken first (BG:673-716).
//   The indicator itself is then no wider than what is left (BG:711-713).
// - A child that is pressed grows, by its share pressed of the smaller of expandedRatio
//   times its width and what its neighbors may give (their compressionLimit), and the
//   neighbors give that: the first and the last child take it from their one neighbor, a
//   child between two takes half of the ratio from each (BG:718-769). The children are gone
//   through in their order, each with the widths the ones before it left.
// - They stand one after the other from the start with the spacing between them
//   (Arrangement.spacedBy, BG:189-190, 786-793), the overflow indicator after the last one
//   that is shown and its spacing (BG:707-709, 807).
//
// Otherwise than there: the origin counts in whole device pixels and rounds each growth and
// each share of a weight to one (BG:634, 650, 732); here the numbers are logical pixels and
// not rounded, as nothing of the style is placed on whole device pixels.
struct ButtonGroupMeasure
{
    struct Child
    {
        // what it asks for: maxIntrinsicWidth (BG:597)
        double width = 0.0;
        // Modifier.weight; 0 for none (BG:913-914)
        double weight = 0.0;
        // the value of its pressed animation, 0 at rest and 1 when pressed (BG:918)
        double pressed = 0.0;
        // how much it may be compressed by a neighbor that grows (BG:920)
        double compressionLimit = 0.0;
    };

    static constexpr double unbounded = std::numeric_limits<double>::infinity();

    // The width of each child, of those that are left out too (as it would be)
    QList<double> widths;
    // How many children are shown, from the first one (BG:716)
    int shown = 0;
    // Where the overflow indicator stands when not all are shown (BG:807)
    double shownSpace = 0.0;
    // The most the overflow indicator may be wide: what the children that are shown and
    // their spacing leave of the group (BG:711-713)
    double overflowRoom = 0.0;
    // What the children that are shown, their spacing and the indicator need (BG:675, 783)
    double space = 0.0;

    // maxWidth: the width of the group, or unbounded for one without a width of its own
    static ButtonGroupMeasure of(const QList<Child> &children, double spacing,
                                 double expandedRatio, double maxWidth, double overflowWidth);

    // Where the children that are shown begin, from the left edge of a group of that width,
    // and from its right edge when it is mirrored (BG:786-793)
    QList<double> positions(double spacing, double groupWidth, bool mirrored) const;
};

// The pressed animation of a child of a button group, and nothing an app uses: the origin's
// EnlargeOnPressNode (BG:995-1042). A number that a spring takes to 1 while the child is
// pressed and back to 0 when it is let go, with the velocity it has; pressed again on its
// way back it grows from rest, since that press cancels the way back (BG:1032-1037; compose
// animation core 1.12.0: Animatable.kt:324-326, 354-357; the scene
// press_again_on_the_way_back of tools/compose_reference shows it). A child that is let go
// early still grows: the way back begins only once the number is beyond releaseThreshold, or
// after longestWait (BG:1035-1037, 1287-1294). Pressed again while it waits, it goes on to 1.
// The owner gives it the time of its clock.
class ButtonGroupPress
{
public:
    static constexpr double releaseThreshold = 0.75; // BG:1036
    static constexpr double longestWait = 1000.0; // MAX_WAIT_TIME_MILLIS, BG:1437

    ButtonGroupPress();

    double value() const { return m_value.value(); }
    bool isPressed() const { return m_pressed; }
    // on its way, or waiting to go back
    bool isRunning() const { return m_value.isRunning() || m_waiting; }

    // The spring is that of the way that begins with this, or of the way back that begins
    // when the wait is over
    void setPressed(bool pressed, const SpringDescription &spring);
    // There at once: for a change that nobody sees
    void jumpTo(bool pressed);
    void advance(double milliseconds);

private:
    SpringController m_value;
    bool m_pressed = false;
    bool m_waiting = false;
    double m_waited = 0.0;
};

} // namespace Material3
