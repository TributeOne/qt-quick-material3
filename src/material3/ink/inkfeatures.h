// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the class below keeps the highlights and the
// splashes of one ink response the way the state of its InkResponse does (ink_well.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "inkripple.h"

#include <QtQml/qqmlregistration.h>
#include <QtGui/QVector4D>
#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QRectF>
#include <QtCore/QSizeF>

#include <array>

namespace Material3 {

// The inside of StateLayer, and nothing an app uses: StateLayer.qml gives it the states
// of a control and a clock, and draws what it computes. It may change with StateLayer at
// any time.
//
// It holds what the source's InkResponse holds (ink_well.dart:886-889): one highlight for
// each of the states hovered, focused and pressed, and the ripples, of which the last one
// is the current one while its press lasts. The highlights fade on their own and are
// painted over each other; with one color for all of them that is one layer whose opacity
// is highlightOpacity. A ripple is a circle (x, y, radius, opacity) that is painted under
// the highlights. The highlights are weighed by colorAlpha, the alpha of the layer's
// color, and the ripples by rippleColorAlpha, that of the ripple's color, which is the
// same unless the ripple has a color of its own (the source's splash color beside its
// highlight color, ink_well.dart:1073-1078, 1132-1135).
//
// Time comes in through the property clock, in whole milliseconds, which an animation of
// StateLayer.qml writes while animating is set. There is no other clock: between two
// values of it nothing moves, and what happens in between happens at the last value.
class InkFeatures : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool hovered READ isHovered WRITE setHovered NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool focused READ isFocused WRITE setFocused NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool pressed READ isPressed WRITE setPressed NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal pressX READ pressX WRITE setPressX NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal pressY READ pressY WRITE setPressY NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QSizeF size READ size WRITE setSize NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QRectF rippleRect READ rippleRect WRITE setRippleRect NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal colorAlpha READ colorAlpha WRITE setColorAlpha NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal rippleColorAlpha READ rippleColorAlpha WRITE setRippleColorAlpha
               NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal hoverOpacity READ hoverOpacity WRITE setHoverOpacity NOTIFY inputsChanged
               FINAL)
    Q_PROPERTY(qreal focusOpacity READ focusOpacity WRITE setFocusOpacity NOTIFY inputsChanged
               FINAL)
    Q_PROPERTY(qreal pressedOpacity READ pressedOpacity WRITE setPressedOpacity
               NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal clock READ clock WRITE setClock NOTIFY clockChanged FINAL)
    Q_PROPERTY(bool animating READ isAnimating NOTIFY animatingChanged FINAL)
    Q_PROPERTY(bool drawn READ isDrawn NOTIFY drawnChanged FINAL)
    Q_PROPERTY(qreal highlightOpacity READ highlightOpacity NOTIFY featuresChanged FINAL)
    Q_PROPERTY(QVector4D ripple0 READ ripple0 NOTIFY featuresChanged FINAL)
    Q_PROPERTY(QVector4D ripple1 READ ripple1 NOTIFY featuresChanged FINAL)
    Q_PROPERTY(QVector4D ripple2 READ ripple2 NOTIFY featuresChanged FINAL)
    Q_PROPERTY(QVector4D ripple3 READ ripple3 NOTIFY featuresChanged FINAL)
    QML_ELEMENT

public:
    // The source keeps every ripple until it has faded (ink_well.dart:886, 1264-1266).
    // Here the newest four are drawn, the number the shader has room for; a fifth press
    // within the 375 ms of a fade drops the oldest ripple early.
    static constexpr int maxRipples = 4;

    explicit InkFeatures(QObject *parent = nullptr);

    bool isEnabled() const { return m_enabled; }
    void setEnabled(bool enabled);
    bool isHovered() const { return m_hovered; }
    void setHovered(bool hovered);
    bool isFocused() const { return m_focused; }
    void setFocused(bool focused);
    bool isPressed() const { return m_pressed; }
    void setPressed(bool pressed);
    qreal pressX() const { return m_pressPoint.x(); }
    void setPressX(qreal x);
    qreal pressY() const { return m_pressPoint.y(); }
    void setPressY(qreal y);
    QSizeF size() const { return m_size; }
    void setSize(QSizeF size);
    // The box a ripple takes its target radius and the middle it moves to from, in the
    // item's coordinates: the source's InkWell box (ink_ripple.dart:43-53, 239-244), which
    // may reach beyond the clip, as in a segment of a SegmentedButton
    // (segmented_button.dart:1086-1108). An empty box is the item, (0, 0, size).
    QRectF rippleRect() const { return m_rippleRect; }
    void setRippleRect(QRectF rect);
    qreal colorAlpha() const { return m_colorAlpha; }
    void setColorAlpha(qreal alpha);
    qreal rippleColorAlpha() const { return m_rippleColorAlpha; }
    void setRippleColorAlpha(qreal alpha);
    qreal hoverOpacity() const { return m_opacities[Hover]; }
    void setHoverOpacity(qreal opacity);
    qreal focusOpacity() const { return m_opacities[Focus]; }
    void setFocusOpacity(qreal opacity);
    qreal pressedOpacity() const { return m_opacities[Pressed]; }
    void setPressedOpacity(qreal opacity);

    qreal clock() const { return m_clock; }
    void setClock(qreal milliseconds);

    // Whether what is shown changes with time: the clock has to run
    bool isAnimating() const { return m_animating; }
    // Whether there is anything to draw, now or with the next value of the clock
    bool isDrawn() const { return m_drawn; }
    qreal highlightOpacity() const { return m_highlightOpacity; }
    QVector4D ripple0() const { return m_rippleValues[0]; }
    QVector4D ripple1() const { return m_rippleValues[1]; }
    QVector4D ripple2() const { return m_rippleValues[2]; }
    QVector4D ripple3() const { return m_rippleValues[3]; }

    // The press was given up without a release: the ripple that is held is canceled
    // (ink_well.dart:1285-1290). Nothing happens when none is held.
    Q_INVOKABLE void cancel();
    // The press ended as a tap. pressed turning false says the same; this is for a control
    // that learns only after it whether the press was released or given up: of cancel() and
    // confirm() in one moment the last one counts.
    Q_INVOKABLE void confirm();

    // The corner radii as they are drawn in an item of the given size, for the shader:
    // top left, top right, bottom left, bottom right (scaledCornerRadii in inkripple.h)
    Q_INVOKABLE static QVector4D cornerRadii(QSizeF size, qreal topLeft, qreal topRight,
                                             qreal bottomLeft, qreal bottomRight);

signals:
    void inputsChanged();
    void clockChanged();
    void animatingChanged();
    void drawnChanged();
    void featuresChanged();

private:
    // _HighlightType (ink_well.dart:881)
    enum HighlightType { Pressed, Hover, Focus, HighlightTypeCount };

    struct Highlight
    {
        bool active = false;
        double progress = 0.0;
    };

    struct Ripple
    {
        double pressedAt = 0.0;
        double endedAt = 0.0;
        InkRipple::End end = InkRipple::Held;
        QPointF position;
        double targetRadius = 0.0;
        int colorAlpha = 0;
    };

    void setOpacity(HighlightType type, qreal opacity);
    void setHighlightActive(HighlightType type, bool active);
    int alphaOf(HighlightType type) const;
    int rippleAlpha() const;
    QRectF effectiveRippleRect() const;
    void endCurrentRipple(InkRipple::End end);
    void turnLastRipple(InkRipple::End from, InkRipple::End to);
    void advance(double elapsed);
    void update();

    bool m_enabled = true;
    bool m_hovered = false;
    bool m_focused = false;
    bool m_pressed = false;
    QPointF m_pressPoint;
    QSizeF m_size;
    QRectF m_rippleRect;
    qreal m_colorAlpha = 1.0;
    qreal m_rippleColorAlpha = 1.0;
    std::array<qreal, HighlightTypeCount> m_opacities {};

    qreal m_clock = 0.0;
    // the time everything is measured in: the sum of the steps of the clock
    double m_now = 0.0;

    std::array<Highlight, HighlightTypeCount> m_highlights;
    // the oldest first; the last one is the current one while it is held
    QList<Ripple> m_ripples;

    bool m_animating = false;
    bool m_drawn = false;
    qreal m_highlightOpacity = 0.0;
    std::array<QVector4D, maxRipples> m_rippleValues;
};

} // namespace Material3
