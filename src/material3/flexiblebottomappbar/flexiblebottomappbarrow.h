// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the row of its
// FlexibleBottomAppBar with the two arrangements of its BottomAppBarDefaults
// (commonMain/androidx/compose/material3/AppBar.kt, Copyright 2021 The Android Open Source
// Project), with the spacing of its tokens
// (commonMain/androidx/compose/material3/tokens/DockedToolbarTokens.kt, Copyright 2025 The
// Android Open Source Project). Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: AB is compose material3: AppBar.kt, DT compose material3:
// tokens/DockedToolbarTokens.kt.

#pragma once

#include "wrap/childlayout.h"

namespace Material3 {

// The row of a FlexibleBottomAppBar, and nothing an app uses: it places the children of the
// bar as the origin's Row does with one of the two arrangements of BottomAppBarDefaults
// (AB:1379-1387, 2354-2361).
//
// - SpaceBetween, FlexibleHorizontalArrangement (AB:2355): the first child at the start, the
//   last at the end and the same room between each two; one child alone stands at the
//   start. The last child is placed from the end, so that the shares sum exactly.
// - Fixed, FlexibleFixedHorizontalArrangement (AB:2360-2361): the children 32 apart,
//   ContainerMaxSpacing (DT:34-35), together in the middle.
// - Each child keeps its size and stands in the middle of the height (AB:1385). In a
//   mirrored layout the row goes from the right.
// - The implicit size is that of the children side by side, 32 apart in the fixed
//   arrangement, and of the highest.
// - As with Qt's positioners, a child that is not visible has no place, and neither has one
//   without a width or without a height, which a Repeater is.
//
// Otherwise than in the origin: no number is rounded to whole device pixels. Children that
// do not fit keep their sizes and stand one after the other from the start, without room
// between them in the first arrangement and 32 apart in the second, and go beyond the end:
// what the origin's arrangements do then (Compose Foundation Layout, which is not among the
// pinned sources) is not ported, and its row would make the children narrower first.
class FlexibleBottomAppBarRow : public ChildLayout
{
    Q_OBJECT
    Q_PROPERTY(int arrangement READ arrangement WRITE setArrangement NOTIFY arrangementChanged
               FINAL)
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY mirroredChanged FINAL)
    QML_ELEMENT

public:
    enum Arrangement {
        SpaceBetween,
        Fixed,
    };
    Q_ENUM(Arrangement)

    // DockedToolbarTokens.ContainerMaxSpacing (AB:2360-2361; DT:34-35)
    static constexpr qreal fixedSpacing = 32.0;

    explicit FlexibleBottomAppBarRow(QQuickItem *parent = nullptr);

    int arrangement() const { return m_arrangement; }
    void setArrangement(int arrangement);
    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);

signals:
    void arrangementChanged();
    void mirroredChanged();

protected:
    void arrange(const QList<QQuickItem *> &children) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private:
    int m_arrangement = SpaceBetween;
    bool m_mirrored = false;
};

} // namespace Material3
