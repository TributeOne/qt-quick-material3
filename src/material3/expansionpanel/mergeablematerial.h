// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its MergeableMaterial (mergeable_material.dart); and from
// the Flutter framework 3.47.9 (https://github.com/flutter/flutter): how a border goes from one
// to another (painting/borders.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// Short reference: MM is mergeable_material.dart.

#pragma once

#include "implicitway.h"

#include <QtGui/QColor>
#include <QtCore/QList>

namespace Material3 {

// What moves between the slices of a material that parts and merges, as numbers, and nothing an
// app uses: the gaps, the corners beside them and the dividers. An ExpansionPanelList is made of
// it, the only one in the source that uses the widget; it draws the slices and the shadows.
//
// The source has a list of slices and gaps with keys. The keys an ExpansionPanelList gives count
// the places (expansion_panel.dart:400, 462, 489): a slice is its index, and the gap after it has
// one key whichever of its neighbors asked for it. So what the source finds by comparing keys
// (MM:280-466) is here: a gap for every place between two slices, which is there or not, and
// slices that come and go at the end.
//
// All of it takes 200 ms along fastOutSlowIn (MM:188-192, 579-580), whatever the
// animationDuration of the list is.
class MergeableMaterial
{
public:
    static constexpr double duration = 200.0; // theme.dart:20
    // kMaterialEdges[MaterialType.card] (material.dart:74; MM:478)
    static constexpr double cornerRadius = 2.0;
    static constexpr double dividerWidth = 0.5; // MM:560

    // One side of a slice's border. None is without a width and in a black that is transparent,
    // from which and to which the source's color goes (flutter: painting/borders.dart:277-296)
    struct Divider
    {
        double width = 0.0;
        QColor color { 0, 0, 0, 0 };
    };

    // The slices, whether there is a gap after each but the last one, and the color of the
    // dividers. What is new goes there from now on, or is there with atOnce.
    void update(const QList<bool> &gapAfter, qsizetype slices, const QColor &dividerColor,
                bool atOnce);
    void advance(double milliseconds);
    bool isRunning() const;

    // A gap is there from the moment it begins to grow until it has closed. The slices on its
    // sides are two pieces of material then, with a shadow each (MM:540-548, 690-701).
    bool hasGap(qsizetype after) const;
    // How much of its size it has
    double gapShare(qsizetype after) const;

    double topRadius(qsizetype slice) const;
    double bottomRadius(qsizetype slice) const;
    Divider topDivider(qsizetype slice) const { return side(slice, 0); }
    Divider bottomDivider(qsizetype slice) const { return side(slice, 1); }

private:
    struct Gap
    {
        bool present = false;
        AnimationController controller { duration };
    };
    struct Slice
    {
        ImplicitWay way;
        bool divided[2] = { false, false };
        QColor color;
        Divider from[2];
        Divider to[2];
    };

    void updateGap(Gap &gap, bool wanted, bool atOnce);
    bool isDividedAt(qsizetype place) const;
    Divider side(qsizetype slice, int index) const;

    QList<Gap> m_gaps;
    QList<Slice> m_slices;
};

} // namespace Material3
