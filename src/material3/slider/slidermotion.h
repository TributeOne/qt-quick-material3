// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what its Slider paints at a moment (slider.dart, the
// state _SliderState and the render object _RenderSlider; slider_parts.dart;
// slider_value_indicator_shape.dart) with the defaults of Material 3 of 2023
// (slider.dart:2188-2267).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "slidermotionbase.h"

namespace Material3 {

// What the Slider shows at a moment (slidermotionbase.h). ended() comes also after each step
// of a key, a wheel or an assistive technology.
class SliderMotion : public SliderMotionBase
{
    Q_OBJECT
    Q_PROPERTY(qreal position READ position WRITE setPosition NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool focused READ isFocused WRITE setFocused NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal shownPosition READ shownPosition NOTIFY placeChanged FINAL)
    Q_PROPERTY(qreal thumbCenter READ thumbCenter NOTIFY placeChanged FINAL)
    Q_PROPERTY(qreal elevation READ elevation NOTIFY overlayChanged FINAL)
    Q_PROPERTY(bool overlayShown READ isOverlayShown NOTIFY overlayChanged FINAL)
    Q_PROPERTY(QColor secondaryTrackColor READ secondaryTrackColor NOTIFY colorsChanged FINAL)
    QML_ELEMENT

public:
    explicit SliderMotion(QObject *parent = nullptr);

    // The value after one step of a key or an assistive technology: _semanticActionUnit, with
    // unit for a continuous slider (slider.dart:1987, 2028-2034)
    static double stepped(double position, double division, double unit, int steps);

    // The position of the template
    qreal position() const { return m_position; }
    void setPosition(qreal position);
    bool isFocused() const { return m_focused; }
    void setFocused(bool focused);

    qreal shownPosition() const { return m_placeShown; }
    qreal thumbCenter() const { return m_thumbCenter; }
    qreal elevation() const { return m_elevation; }
    bool isOverlayShown() const { return m_overlayShown; }
    QColor secondaryTrackColor() const { return m_colors.secondaryTrack; }

    // One step of a key or an assistive technology (slider.dart:2000-2034): moved() when the
    // value changes, and ended()
    Q_INVOKABLE void step(int steps, qreal unit);

protected:
    SliderInput &input() override { return m_input; }
    QList<QObject *> nodes() const override;
    QObject *activeNode() const override;
    void agree() override;
    void retarget() override;
    void restPlaces() override;
    void advancePlaces(double elapsed) override { m_place.advance(elapsed); }
    bool placesMove() const override { return m_place.isMoving(); }
    void updateHover(bool pointed) override;
    void updatePlaces() override;
    void updateOverlay(double radius, double share) override;
    Colors colorsAt(double enabled) const override;
    bool overlayRests() const override { return m_focused || m_onThumb; }
    bool indicatorRests() const override { return m_focused && division() > 0.0; }

private:
    SliderInput m_input;

    qreal m_position = 0.0;
    bool m_focused = false;
    // hoveringThumb (slider.dart:1415-1425)
    bool m_onThumb = false;
    Place m_place;

    double m_placeShown = 0.0;
    double m_thumbCenter = 0.0;
    double m_elevation = 1.0;
    bool m_overlayShown = false;
};

} // namespace Material3
