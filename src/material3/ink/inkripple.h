// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages) and the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): the functions below are what its InkRipple
// (ink_ripple.dart), its InkHighlight (ink_highlight.dart) and the state of its InkResponse
// (ink_well.dart) compute, as functions of time, with what they use of the framework's
// animation classes and of the engine's RRect.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtCore/QPointF>
#include <QtCore/QSizeF>

#include <array>

namespace Material3 {

// The source's ripple, InkRipple, as a pure function of time: what paintFeature() draws at
// a moment after the press, for a ripple that is still held, was confirmed (the press was
// released) or was canceled. Nothing here reads a clock. All times are in milliseconds.
//
// The source also has InkSparkle, the default on Android (theme_data.dart:509-513), and
// InkSplash. They are not ported: on every platform the ripple is this one.
struct InkRipple
{
    static constexpr double unconfirmedDuration = 1000.0; // ink_ripple.dart:19
    static constexpr double fadeInDuration = 75.0; // ink_ripple.dart:20
    static constexpr double radiusDuration = 225.0; // ink_ripple.dart:21
    static constexpr double fadeOutDuration = 375.0; // ink_ripple.dart:22
    static constexpr double cancelDuration = 75.0; // ink_ripple.dart:23
    // The alpha stays for this share of the fade out and then falls (ink_ripple.dart:26)
    static constexpr double fadeOutIntervalStart = 225.0 / 375.0;
    // The radius grows from this share of the target radius (ink_ripple.dart:158) ...
    static constexpr double startRadiusFactor = 0.30;
    // ... to the target radius and this much more (ink_ripple.dart:158)
    static constexpr double endRadiusOutset = 5.0;

    enum End {
        Held, // the press lasts
        Confirmed, // InkRipple.confirm() (ink_ripple.dart:198-205): the press was released
        Canceled, // InkRipple.cancel() (ink_ripple.dart:208-218)
    };

    // What is drawn: a circle around center in the color's own red, green and blue with
    // this alpha (0 to 255), clipped to the shape of the item.
    struct Frame
    {
        QPointF center;
        double radius = 0.0;
        int alpha = 0;
        // The source has disposed of the ripple (ink_ripple.dart:220-224): nothing is drawn
        // from now on
        bool finished = false;
        // The frame is the same at every later time: no animation is needed for it
        bool settled = false;
    };

    // The radius the ripple grows toward: half of the diagonal of the item, whatever the
    // point of the press (ink_ripple.dart:43-53; position is not used there).
    static double targetRadius(QSizeF size);

    // The ripple sincePress after the press at position in an item of the given size.
    // sinceEnd is the time since it was confirmed or canceled, and is not looked at while it
    // is held. colorAlpha is the alpha of the ripple's color, 0 to 255: the overlay color of
    // the pressed state (ink_well.dart:1132-1135).
    static Frame frame(double sincePress, double sinceEnd, End end, int colorAlpha,
                       double targetRadius, QPointF position, QSizeF size);
};

// The source's InkHighlight, the uniform overlay of one state, as a pure function: it
// fades in when the state begins and out when it ends, linearly, and turns around from
// where it is (ink_highlight.dart:57-61, 80-89).
struct InkHighlight
{
    // InkResponse.getFadeDurationForType (ink_well.dart:1033-1041); hoverDuration is not
    // set by the source's buttons.
    static constexpr double pressedFadeDuration = 200.0; // ink_well.dart:1036
    static constexpr double hoverFadeDuration = 50.0; // ink_well.dart:1039
    static constexpr double focusFadeDuration = 50.0; // ink_well.dart:1039

    // The progress, 0 to 1, after elapsed milliseconds of fading toward 1 (active) or
    // toward 0. A controller that runs forward or backward from a value in between takes
    // the share of its duration that is left (flutter: animation/animation_controller.dart:
    // 652-666): the speed is always one duration for the whole way.
    static double progress(double from, double elapsed, double duration, bool active);

    // IntTween(begin: 0, end: color.alpha) at the progress (ink_highlight.dart:61, 130;
    // flutter: animation/tween.dart:484)
    static int alpha(int colorAlpha, double progress);
};

// The alpha, 0 to 255, of a color with the given opacity, as the source's generated
// defaults make their overlay colors: Color.withOpacity (flutter 3.47.9:
// engine/src/flutter/lib/ui/painting.dart:345-348). baseAlpha, 0 to 1, is the alpha of the
// color the opacity is applied to; the source's colors are opaque there.
int overlayAlpha(double opacity, double baseAlpha = 1.0);

// The opacity of the overlay color for a set of states: pressed before hovered before
// focused, the order in which the source's generated defaults test them
// (filled_button_defaults_m3.g.dart:46-54). 0 without any of the three. The source resolves
// the color of a ripple with the states of the moment (ink_well.dart:1132-1135), in which
// the pressed state is always set (ink_well.dart:1263).
double overlayOpacity(bool pressed, bool hovered, bool focused, double pressedOpacity,
                      double hoverOpacity, double focusOpacity);

// The corner radii of a rounded rectangle of the given size as they are drawn: negative
// radii count as 0, and when two radii on one side are together longer than the side, all
// four are scaled down by the same factor (RRect.scaleRadii, flutter 3.47.9:
// engine/src/flutter/lib/ui/geometry.dart:1361-1397). A radius larger than any item, like
// Shapes::full, so becomes half of the shorter side. The order is top left, top right,
// bottom left, bottom right.
std::array<double, 4> scaledCornerRadii(QSizeF size, double topLeft, double topRight,
                                        double bottomLeft, double bottomRight);

} // namespace Material3
