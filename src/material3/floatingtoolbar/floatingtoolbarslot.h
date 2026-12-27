// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the row or
// the column of a content of its HorizontalFloatingToolbar and VerticalFloatingToolbar
// (commonMain/androidx/compose/material3/FloatingToolbar.kt). Copyright 2024 The Android Open
// Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The
// Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: FT is compose material3: FloatingToolbar.kt.

#pragma once

#include "wrap/childlayout.h"

namespace Material3 {

// One content of a floating toolbar, and nothing an app uses: the row or the column in which
// the origin puts its leading content, its content and its trailing content (FT:1520, 1547,
// 1555, 1744, 1771, 1779; with a floating action button FT:1587-1597, 1811-1821).
//
// - The children stand one after the other, each at its own size and without a gap, a row
//   from the right in a mirrored layout. Across, a child stands at the top of a row and at
//   the start of a column, as in the origin's Row and Column with their default alignment,
//   or in the middle (centered), as in the row and the column of a toolbar with a floating
//   action button (FT:1592, 1816).
// - The implicit size is that of the children.
// - As with Qt's positioners, a child that is not visible has no place, and neither has one
//   without a width or without a height, which a Repeater is.
class FloatingToolbarSlot : public ChildLayout
{
    Q_OBJECT
    QML_ANONYMOUS

public:
    explicit FloatingToolbarSlot(QQuickItem *parent = nullptr);

    void setVertical(bool vertical);
    void setMirrored(bool mirrored);
    void setCentered(bool centered);

    // The length along the toolbar and the size across it
    double length() const { return m_vertical ? implicitHeight() : implicitWidth(); }
    double cross() const { return m_vertical ? implicitWidth() : implicitHeight(); }

signals:
    // After the children were placed: the toolbar places its contents then
    void arranged();

protected:
    void arrange(const QList<QQuickItem *> &children) override;

private:
    bool m_vertical = false;
    bool m_mirrored = false;
    bool m_centered = false;
};

} // namespace Material3
