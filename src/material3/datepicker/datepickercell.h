// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what a day and a year of its date pickers show of their
// states (calendar_date_picker.dart, ink_well.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive the motion of the colors is that of Material's library for Jetpack
// Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/DatePicker.kt). Copyright 2022 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include "ink/inkonneed.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtGui/QColor>

#include <memory>

namespace Material3 {

// The background of a day or of a year, and nothing an app uses: its ink, which is made with the
// first hover, focus or press (ink/inkonneed.h), since a month has up to 31 days and three months
// are there; and its two colors at a moment.
//
// The colors change at once, as in the source. With Material 3 Expressive a cell that is selected
// or can be chosen, or no longer, goes over to its new colors by the default effects spring of the
// motion scheme, as Compose's days and years do (DatePicker.kt:959-986, 996-1016, 1026-1045,
// 1054-1066), where somebody sees it. Any other change of a color, that of the theme, is there at
// once.
class DatePickerCell : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *control READ control WRITE setControl NOTIFY controlChanged FINAL)
    // A mouse over the cell, never a finger
    Q_PROPERTY(bool hovered READ isHovered WRITE setHovered NOTIFY hoveredChanged FINAL)
    // Whether the ink ends with the circle in the middle, and not with the cell
    Q_PROPERTY(bool round MEMBER m_round NOTIFY roundChanged FINAL)
    Q_PROPERTY(QColor overlayColor READ overlayColor WRITE setOverlayColor
               NOTIFY overlayColorChanged FINAL)
    // What the colors belong to
    Q_PROPERTY(bool selected READ isSelected WRITE setSelected NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool disabled READ isDisabled WRITE setDisabled NOTIFY stateChanged FINAL)
    // The colors at rest
    Q_PROPERTY(QColor fill READ fill WRITE setFill NOTIFY colorsChanged FINAL)
    Q_PROPERTY(QColor foreground READ foreground WRITE setForeground NOTIFY colorsChanged FINAL)
    // What is shown now
    Q_PROPERTY(QColor shownFill READ shownFill NOTIFY shownChanged FINAL)
    Q_PROPERTY(QColor shownForeground READ shownForeground NOTIFY shownChanged FINAL)
    // Null until it was needed
    Q_PROPERTY(QQuickItem *ink READ ink NOTIFY inkChanged FINAL)
    QML_ELEMENT

public:
    explicit DatePickerCell(QQuickItem *parent = nullptr);
    ~DatePickerCell() override;

    QQuickItem *control() const { return m_ink.control(); }
    void setControl(QQuickItem *control);
    bool isHovered() const { return m_ink.isHovered(); }
    void setHovered(bool hovered);
    QColor overlayColor() const { return m_ink.overlayColor(); }
    void setOverlayColor(const QColor &color);
    bool isSelected() const { return m_selected; }
    void setSelected(bool selected);
    bool isDisabled() const { return m_disabled; }
    void setDisabled(bool disabled);
    QColor fill() const { return m_fill; }
    void setFill(const QColor &color);
    QColor foreground() const { return m_foreground; }
    void setForeground(const QColor &color);
    QColor shownFill() const { return m_shownFill; }
    QColor shownForeground() const { return m_shownForeground; }
    QQuickItem *ink() const { return m_ink.ink(); }

    // It takes no pointer from what lies below
    bool contains(const QPointF &) const override { return false; }

signals:
    void controlChanged();
    void hoveredChanged();
    void roundChanged();
    void overlayColorChanged();
    void stateChanged();
    void colorsChanged();
    void shownChanged();
    void inkChanged();

protected:
    void componentComplete() override;
    void updatePolish() override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;

private:
    class Fade;

    void change();
    void settle();
    void show(const QColor &fill, const QColor &foreground);
    void showFade();

    InkOnNeed m_ink { this };
    QColor m_fill { 0, 0, 0, 0 };
    QColor m_foreground { 0, 0, 0, 0 };
    QColor m_shownFill { 0, 0, 0, 0 };
    QColor m_shownForeground { 0, 0, 0, 0 };
    std::unique_ptr<Fade> m_fade;
    bool m_round = false;
    bool m_selected = false;
    bool m_disabled = false;
    // Whether the state is another one than in the last frame
    bool m_otherState = false;
    bool m_drawn = false;
};

} // namespace Material3
