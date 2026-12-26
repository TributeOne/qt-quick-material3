// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what its Radio paints (radio.dart, the painter
// _RadioPainter) with the defaults of Material 3 (generated/radio_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// With Material 3 Expressive, which the Material library does not have for its Radio: what of
// a radio button the springs of the motion scheme move and where the dot is kept in range,
// from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/RadioButton.kt). Copyright 2021 The Android Open
// Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md.
//
// Short references: RD is radio.dart, RDD generated/radio_defaults_m3.g.dart, TG flutter:
// widgets/toggleable.dart.

#pragma once

#include "color/colorscheme.h"
#include "toggle/togglemotion.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtGui/QColor>
#include <QtCore/QPointer>

namespace Material3 {

// What a radio button shows at a moment, and nothing an app uses: RadioIndicator.qml gives it
// the states and draws the ring. The dot and the circle of the reaction it makes itself when
// they are first seen: in a group one button has a dot, and most never show a reaction.
//
// The ring and the dot have one color (RD:725-741, 840-851), that of the fill for the value off
// and on (RDD:18-49) mixed by the position; a disabled radio button is the item's effective
// enabled.
//
// With Material 3 Expressive (toggle/togglemotion.h) the dot's radius is 4.5 times the share
// of the fast spatial spring, in the place of the position: beyond 4.5 on its way with the
// expressive scheme, and no dot below 0 (compose material3: RadioButton.kt:105-110, 156-158).
// The color is mixed by the share of the default effects spring, and is that of the value at
// once while the button is disabled (RadioButton.kt:112-121). The radii and the colors at the
// ends stay the source's, as do the reaction and the change of the color with a hover or the
// focus, at once.
class RadioLook : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(bool checked READ isChecked WRITE setChecked NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool hovered READ isHovered WRITE setHovered NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool focused READ isFocused WRITE setFocused NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool pressed READ isPressed WRITE setPressed NOTIFY inputsChanged FINAL)
    Q_PROPERTY(Material3::ColorScheme colorScheme READ colorScheme WRITE setColorScheme
               NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal position READ dotPosition NOTIFY positionChanged FINAL)
    Q_PROPERTY(QColor color READ color NOTIFY colorChanged FINAL)
    Q_PROPERTY(QQuickItem *dotItem READ dotItem NOTIFY partsChanged FINAL)
    Q_PROPERTY(QQuickItem *reactionItem READ reactionItem NOTIFY partsChanged FINAL)
    QML_ELEMENT

public:
    static constexpr double dotRadius = 4.5; // _kInnerRadius (RD:34)

    explicit RadioLook(QQuickItem *parent = nullptr);
    ~RadioLook() override;

    // The color of the ring and the dot for a value (RDD:18-49). A press is no state here: the
    // states of a toggle do not hold it (TG:297-302).
    static QColor fillColor(const ColorScheme &colors, bool enabled, bool checked, bool hovered,
                            bool focused);

    bool isChecked() const { return m_motion.checkState() == Qt::Checked; }
    void setChecked(bool checked);
    // The states of the reaction: a mouse over the item, the focus from the keyboard, a press
    bool isHovered() const { return m_motion.isHovered(); }
    void setHovered(bool hovered);
    bool isFocused() const { return m_motion.isFocused(); }
    void setFocused(bool focused);
    bool isPressed() const { return m_motion.isPressed(); }
    void setPressed(bool pressed);
    ColorScheme colorScheme() const { return m_motion.colorScheme(); }
    void setColorScheme(const ColorScheme &colors);

    // The position of the source, from 0, off, to 1, on
    qreal dotPosition() const { return m_motion.position(); }
    // What moves it; for tests
    const ToggleMotion *motion() const { return &m_motion; }
    QColor color() const { return m_color; }
    // Null until they are first seen
    QQuickItem *dotItem() const { return m_dot; }
    QQuickItem *reactionItem() const { return m_reaction; }

signals:
    void inputsChanged();
    void positionChanged();
    void colorChanged();
    void partsChanged();

protected:
    void componentComplete() override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private:
    void showColor();
    void showDot();
    void showReaction();
    void draw(QPointer<QQuickItem> &circle, double radius, const QColor &color);

    ToggleMotion m_motion;
    QColor m_color;
    QPointer<QQuickItem> m_dot;
    QPointer<QQuickItem> m_reaction;
};

} // namespace Material3
