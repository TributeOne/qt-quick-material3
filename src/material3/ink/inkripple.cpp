// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages) and the Flutter framework 3.47.9
// (https://github.com/flutter/flutter), see inkripple.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "inkripple.h"

#include "motion/easings.h"

#include <algorithm>
#include <cmath>

namespace Material3 {

// Curves.ease (flutter: animation/curves.dart:1522), the curve of the radius and of the
// way of the center (ink_ripple.dart:192, 243)
static constexpr Cubic easeCurve { 0.25, 0.1, 0.25, 1.0 };

// Interval(begin, 1.0) with a linear curve (flutter: animation/curves.dart:176-187)
static double intervalToEnd(double begin, double t)
{
    return std::clamp((t - begin) / (1.0 - begin), 0.0, 1.0);
}

// IntTween.lerp (flutter: animation/tween.dart:484). Dart rounds halves away from zero,
// like std::round.
static int lerpInt(int begin, int end, double t)
{
    return int(std::round(begin + (end - begin) * t));
}

double InkRipple::targetRadius(QSizeF size)
{
    // Both diagonals of a rectangle have one length; the source takes the longer of the
    // two (ink_ripple.dart:50-52).
    return std::hypot(size.width(), size.height()) / 2.0;
}

InkRipple::Frame InkRipple::frame(double sincePress, double sinceEnd, End end, int colorAlpha,
                                  double targetRadius, QPointF position, QSizeF size)
{
    sincePress = std::max(sincePress, 0.0);
    sinceEnd = end == Held ? 0.0 : std::clamp(sinceEnd, 0.0, sincePress);
    // when the ripple was confirmed or canceled, after the press
    const double endTime = sincePress - sinceEnd;

    Frame frame;

    // The controller of the radius runs for a second from the press
    // (ink_ripple.dart:151-154). confirm() sets its duration to 225 ms and runs it forward
    // from where it is (ink_ripple.dart:199-201), which takes the share of the 225 ms that
    // is left (flutter: animation/animation_controller.dart:652-666). cancel() leaves it
    // alone.
    double radiusValue;
    if (end == Confirmed) {
        const double atConfirm = std::min(endTime / unconfirmedDuration, 1.0);
        radiusValue = std::min(atConfirm + sinceEnd / radiusDuration, 1.0);
    } else {
        radiusValue = std::min(sincePress / unconfirmedDuration, 1.0);
    }
    const double eased = easeCurve.transform(radiusValue);
    // Tween(begin: targetRadius * 0.30, end: targetRadius + 5.0) (ink_ripple.dart:158)
    const double beginRadius = targetRadius * startRadiusFactor;
    const double endRadius = targetRadius + endRadiusOutset;
    frame.radius = beginRadius + (endRadius - beginRadius) * eased;
    // The center moves from the point of the press to the middle of the item
    // (ink_ripple.dart:240-244)
    const QPointF middle(size.width() / 2.0, size.height() / 2.0);
    frame.center = position + (middle - position) * eased;

    // paintFeature() takes the alpha of the fade in while that controller runs and the one
    // of the fade out otherwise (ink_ripple.dart:236).
    if (end == Canceled) {
        // cancel() stops the fade in and starts the fade out at what the fade in had left
        // to do, over 75 ms to its end (ink_ripple.dart:209-217). The alpha is the fade
        // out's from then on, also where the fade in had not come that far.
        const double fadeInValue = std::min(endTime / fadeInDuration, 1.0);
        const double fadeOutStart = 1.0 - fadeInValue;
        const double fadeOutValue = fadeOutStart >= 1.0
                ? 1.0
                : std::min(fadeOutStart + (1.0 - fadeOutStart) * sinceEnd / cancelDuration,
                           1.0);
        frame.alpha = lerpInt(colorAlpha, 0, intervalToEnd(fadeOutIntervalStart, fadeOutValue));
        frame.finished = fadeOutValue >= 1.0;
    } else if (sincePress < fadeInDuration) {
        // IntTween(begin: 0, end: color.alpha) over 75 ms (ink_ripple.dart:145-148);
        // confirm() lets it run on (ink_ripple.dart:203)
        frame.alpha = lerpInt(0, colorAlpha, sincePress / fadeInDuration);
    } else if (end == Confirmed) {
        // IntTween(begin: color.alpha, end: 0) over 375 ms, in the interval that begins at
        // 225 ms (ink_ripple.dart:163-168, 193-195, 204)
        const double fadeOutValue = std::min(sinceEnd / fadeOutDuration, 1.0);
        frame.alpha = lerpInt(colorAlpha, 0, intervalToEnd(fadeOutIntervalStart, fadeOutValue));
        frame.finished = fadeOutValue >= 1.0;
    } else {
        // held, faded in: the fade out has not begun and gives the whole alpha
        frame.alpha = colorAlpha;
    }

    frame.settled = frame.finished
            || (end == Held && sincePress >= unconfirmedDuration && sincePress >= fadeInDuration);
    return frame;
}

double InkHighlight::progress(double from, double elapsed, double duration, bool active)
{
    const double step = duration > 0.0 ? std::max(elapsed, 0.0) / duration : 1.0;
    return std::clamp(active ? from + step : from - step, 0.0, 1.0);
}

int InkHighlight::alpha(int colorAlpha, double progress)
{
    return lerpInt(0, colorAlpha, std::clamp(progress, 0.0, 1.0));
}

int overlayAlpha(double opacity, double baseAlpha)
{
    return int(std::round(255.0 * std::clamp(opacity * baseAlpha, 0.0, 1.0)));
}

double overlayOpacity(bool pressed, bool hovered, bool focused, double pressedOpacity,
                      double hoverOpacity, double focusOpacity)
{
    if (pressed)
        return pressedOpacity;
    if (hovered)
        return hoverOpacity;
    if (focused)
        return focusOpacity;
    return 0.0;
}

std::array<double, 4> scaledCornerRadii(QSizeF size, double topLeft, double topRight,
                                        double bottomLeft, double bottomRight)
{
    std::array<double, 4> radii { std::max(topLeft, 0.0), std::max(topRight, 0.0),
                                  std::max(bottomLeft, 0.0), std::max(bottomRight, 0.0) };
    const double width = std::max(size.width(), 0.0);
    const double height = std::max(size.height(), 0.0);
    double scale = 1.0;
    // _getMin (flutter 3.47.9: engine/src/flutter/lib/ui/geometry.dart:1361-1367)
    const auto limit = [&scale](double first, double second, double side) {
        const double sum = first + second;
        if (sum > side && sum != 0.0)
            scale = std::min(scale, side / sum);
    };
    limit(radii[2], radii[0], height); // the left side
    limit(radii[0], radii[1], width); // the top side
    limit(radii[1], radii[3], height); // the right side
    limit(radii[3], radii[2], width); // the bottom side
    if (scale < 1.0) {
        for (double &radius : radii)
            radius *= scale;
    }
    return radii;
}

} // namespace Material3
