// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what moves in a panel of its ExpansionPanelList
// (expansion_panel.dart) and in its ExpandIcon (expand_icon.dart); and from the Flutter
// framework 3.47.9 (https://github.com/flutter/flutter): its AnimatedCrossFade
// (widgets/animated_cross_fade.dart), its AnimatedSize (rendering/animated_size.dart) and its
// AnimatedContainer (widgets/implicit_animations.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: EP is expansion_panel.dart, EI expand_icon.dart, CF flutter:
// widgets/animated_cross_fade.dart, AS flutter: rendering/animated_size.dart.

#pragma once

#include "implicitway.h"

#include <QtCore/QMarginsF>

namespace Material3 {

// What moves in one panel of an ExpansionPanelList, as numbers, and nothing an app uses.
//
// Four things move, and they do not turn around in the same way:
// - the header's margin (EP:437-440) and the height of the body (CF:407-415) go from where they
//   are to the new end in the whole animationDuration, also when they turn around;
// - the body's opacity is a function of one value that goes back the way it came, in the share of
//   the animationDuration that it had come (CF:314-320, 343-350);
// - the arrow does so too, in 200 ms (EI:132, 149-155), whatever the animationDuration is.
class ExpansionPanelMotion
{
public:
    static constexpr double iconDuration = 200.0; // EI:132, theme.dart:20

    // Interval(0.4, 1.0, curve: Curves.fastOutSlowIn) (EP:474)
    static double bodyOpacityAt(double value);

    // Goes to a state from now on
    void update(bool expanded, const QMarginsF &margin, double duration);
    // Shows it at once
    void show(bool expanded, const QMarginsF &margin);

    // The height that the body has now, or 0 while the panel is closed: AnimatedSize's
    // performLayout() (AS), with every layout. A body that gets another height while it is open
    // moves the panel there in the duration; one that changes from frame to frame is followed.
    void layOutBody(double height, double duration);
    void showBody(double height);

    void advance(double milliseconds);
    bool isRunning() const;

    bool isExpanded() const { return m_expanded; }
    QMarginsF margin() const;
    double bodyHeight() const;
    double bodyOpacity() const { return bodyOpacityAt(m_fade.value); }
    // Whether there is anything of the body, or will be
    bool hasBody() const;
    // From 0 to half a turn (EI:124-127)
    double iconTurns() const;

private:
    // RenderAnimatedSizeState
    enum SizeState { Stable, Changed, Unstable };

    bool m_expanded = false;
    ImplicitWay m_header;
    QMarginsF m_marginFrom;
    QMarginsF m_marginTo;
    AnimationController m_fade { iconDuration };
    AnimationController m_icon { iconDuration };
    ImplicitWay m_size;
    double m_heightFrom = 0.0;
    double m_heightTo = 0.0;
    SizeState m_sizeState = Stable;
    // The height changed in this frame, which lasts from one tick of the clock to the next:
    // another change belongs to it. The source has one layout in a frame; here there may be
    // several, one with the tick itself, before the animations of the app have moved the body, and
    // more until every text is laid out.
    bool m_changedNow = false;
};

} // namespace Material3
