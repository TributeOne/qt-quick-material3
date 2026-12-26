// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what its TabBar (tabs.dart) computes from the value
// of its TabController (tab_controller.dart): the place of the indicator
// (_IndicatorPainter), the colors of the labels (_TabStyle, _ChangeAnimation,
// _DragAnimation) and the scroll offset (_TabBarState), on the AnimationController of the
// framework (Flutter 3.47.9, https://github.com/flutter/flutter).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// A file name without another word is tabs.dart of material_ui, as in "(:681)".

#pragma once

#include "motion/easings.h"

#include <QtCore/QList>

namespace Material3 {

// Where a bar is between its tabs: the source's TabController. Everything a bar shows of the
// way from one tab to another is a function of these four.
struct TabPosition
{
    // controller.animation.value: 0.0 is the first tab, 1.0 the second, and every value
    // between them a place on the way
    double value = 0.0;
    // controller.index and controller.previousIndex: the chosen tab and the one before it
    int index = 0;
    int previousIndex = 0;
    // controller.indexIsChanging: the value runs to the index by itself. It is false at rest
    // and while somebody else moves the value, as a finger on the pages of a TabBarView
    // does; the value is then at most 1 from the index (:2571-2577).
    bool indexIsChanging = false;
};

// A stretch of the bar, from its left to its right end
struct TabSpan
{
    double left = 0.0;
    double right = 0.0;

    double width() const { return right - left; }
    double center() const { return (left + right) / 2.0; }
};

// The numbers and the arithmetic of a TabBar, as functions without a state. Not for apps:
// TabStrip draws what they say.
struct TabMotion
{
    static constexpr double duration = 300.0; // kTabScrollDuration, constants.dart:51
    // Curves.ease (flutter: animation/curves.dart:1522), tab_controller.dart:272
    static constexpr Cubic curve { 0.25, 0.1, 0.25, 1.0 };
    static constexpr double minimumIndicatorWidth = 24.0; // :35
    static constexpr double startOffset = 52.0; // :34

    // The value the given time after it began to run from `from` to `to`
    // (flutter: animation/animation_controller.dart:976-984)
    static double valueAt(double from, double to, double milliseconds);

    // Where the indicator rests below a tab (indicatorRect(), :609-648): below the label and
    // at least 24 wide (TabBarIndicatorSize.label, the primary tabs), or below the whole tab
    // (TabBarIndicatorSize.tab, the secondary ones), which is the tab's own span.
    static TabSpan labelIndicator(const TabSpan &label);

    // Where the indicator is at a moment, from the places where it rests below each tab.
    //
    // Linear (_applyLinearEffect(), :681-689), the default for the size tab (:1797-1800): it
    // goes over every tab on its way, with their widths.
    static TabSpan linearIndicator(const QList<TabSpan> &rests, const TabPosition &at);
    // Elastic (_applyElasticEffect(), :702-781), the default for the size label: it goes from
    // the tab before to the chosen one whatever lies between them, the end in front ahead of
    // the one behind.
    static TabSpan elasticIndicator(const QList<TabSpan> &rests, const TabPosition &at,
                                    bool mirrored);

    // How much of the selected color the label of a tab has at a moment, 0 for none and 1
    // for all of it (:307-312, 437-450, 845-854, 2094-2144). Only two tabs are on their way,
    // or beside the chosen one; the others have 0. A new choice before the last one has
    // arrived can give values outside of 0 and 1, which mixColors() cuts off as Color.lerp
    // does.
    static double selectedShare(int tab, const TabPosition &at);

    // The contentX at which a scrollable bar shows a tab (_tabScrollOffset(), :1892-1908).
    // first and last are the ends the view can scroll to.
    static double placeOf(const TabSpan &tab, double viewWidth, double first, double last,
                          bool mirrored);
    // The contentX at a moment while the value does not run by itself, from the place of each
    // tab (_scrollToControllerValue(), :1930-1956)
    static double placeAt(const QList<double> &places, const TabPosition &at);
};

} // namespace Material3
