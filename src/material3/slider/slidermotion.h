// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the animations of its Slider and
// what they paint (slider.dart, the state _SliderState and the render object _RenderSlider;
// slider_parts.dart; slider_value_indicator_shape.dart) with the defaults of Material 3 of
// 2023 (slider.dart:2260-2350), on the framework's AnimationController and CurvedAnimation
// (Flutter 3.47.9, https://github.com/flutter/flutter: animation/animation_controller.dart,
// animation/animations.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include "color/colorscheme.h"
#include "motion/animationcontroller.h"
#include "sliderinput.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtGui/QColor>
#include <QtCore/QObject>
#include <QtCore/QPointF>

namespace Material3 {

// What a slider shows at a moment, and nothing an app uses: Slider.qml gives it the states
// and a clock and draws what it computes. It may change with Slider.qml at any time.
//
// The clocks of the source (slider.dart:663-676, 1241-1251):
// - the overlay, the circle around the thumb, 100 ms along fastOutSlowIn, and with it the
//   elevation of the thumb;
// - the value indicator, 100 ms along fastOutSlowIn, shown for at least 500 ms;
// - the change between enabled and disabled, 75 ms along easeInOut;
// - the thumb of a discrete slider, which takes 75 ms along easeInOut to its place, however
//   far that is (:1327-1337). That of a continuous one is there at once.
//
// Time comes in through the property clock, in whole milliseconds, which an animation of
// Slider.qml writes while animating is set. Between two values of it nothing moves.
//
// An interaction is what the source calls active (:1653-1708): from the moment the user
// begins to change the value with a pointer until the pointer is gone, one way or another.
// During it the thumb is where the pointer is, whatever the value becomes meanwhile. ended()
// comes once after it, after everything the control tells of the end, and after each step of a
// key, a wheel or an assistive technology.
class SliderMotion : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(QQuickItem *control READ control WRITE setControl NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal position READ position WRITE setPosition NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal division READ division WRITE setDivision NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool snaps READ snaps WRITE setSnaps NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal travelStart READ travelStart WRITE setTravelStart NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal travelLength READ travelLength WRITE setTravelLength NOTIFY inputsChanged
               FINAL)
    Q_PROPERTY(qreal middle READ middle WRITE setMiddle NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool hovered READ isHovered WRITE setHovered NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QPointF pointer READ pointer WRITE setPointer NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool focused READ isFocused WRITE setFocused NOTIFY inputsChanged FINAL)
    Q_PROPERTY(Material3::ColorScheme colorScheme READ colorScheme WRITE setColorScheme
               NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal clock READ clock WRITE setClock NOTIFY clockChanged FINAL)
    Q_PROPERTY(bool animating READ isAnimating NOTIFY animatingChanged FINAL)
    Q_PROPERTY(qreal shownPosition READ shownPosition NOTIFY placeChanged FINAL)
    Q_PROPERTY(qreal thumbCenter READ thumbCenter NOTIFY placeChanged FINAL)
    Q_PROPERTY(qreal elevation READ elevation NOTIFY overlayChanged FINAL)
    Q_PROPERTY(bool overlayShown READ isOverlayShown NOTIFY overlayChanged FINAL)
    Q_PROPERTY(qreal overlayRadius READ overlayRadius NOTIFY overlayChanged FINAL)
    Q_PROPERTY(QColor overlayColor READ overlayColor NOTIFY overlayChanged FINAL)
    Q_PROPERTY(bool indicatorShown READ isIndicatorShown NOTIFY indicatorChanged FINAL)
    Q_PROPERTY(qreal indicatorScale READ indicatorScale NOTIFY indicatorChanged FINAL)
    Q_PROPERTY(QColor activeTrackColor READ activeTrackColor NOTIFY colorsChanged FINAL)
    Q_PROPERTY(QColor inactiveTrackColor READ inactiveTrackColor NOTIFY colorsChanged FINAL)
    Q_PROPERTY(QColor secondaryTrackColor READ secondaryTrackColor NOTIFY colorsChanged FINAL)
    Q_PROPERTY(QColor activeTickColor READ activeTickColor NOTIFY colorsChanged FINAL)
    Q_PROPERTY(QColor inactiveTickColor READ inactiveTickColor NOTIFY colorsChanged FINAL)
    Q_PROPERTY(QColor thumbColor READ thumbColor NOTIFY colorsChanged FINAL)
    QML_ELEMENT

public:
    static constexpr double overlayDuration = 100.0; // constants.dart:45, slider.dart:723
    static constexpr double indicatorDuration = 100.0; // slider.dart:664
    static constexpr double enableDuration = 75.0; // slider.dart:663
    static constexpr double placeDuration = 75.0; // slider.dart:1250
    static constexpr double leastIndicatorTime = 500.0; // slider.dart:1251
    static constexpr double fullOverlayRadius = 24.0; // slider_value_indicator_shape.dart:192

    explicit SliderMotion(QObject *parent = nullptr);

    // The pure parts. Positions are shares of the way from the first value to the last, a
    // division is the share of one step, 0 for a continuous slider.

    // _discretize (slider.dart:1645-1651)
    Q_INVOKABLE static double snapped(double position, double division);
    // The number of tick marks on a way of that length, 0 where they would be closer than
    // three of their widths (slider.dart:1889-1896; slider_parts.dart:598-604)
    Q_INVOKABLE static int tickCount(double division, double travel);
    // Whether the source paints a tick mark in the color of the active track: it is not
    // beyond the thumb (slider_parts.dart:617-637)
    Q_INVOKABLE static bool tickIsActive(double tick, double shownPosition);
    // The value after one step of a key or an assistive technology: _semanticActionUnit, with
    // unit for a continuous slider (slider.dart:2059, 2100-2106)
    static double stepped(double position, double division, double unit, int steps);
    // fastOutSlowIn of the overlay and the value indicator, easeInOut of the others
    static double curvedAt(double value);
    static double easedAt(double value);
    // How far the box of the value indicator, as wide as it is drawn at the moment, moves
    // towards the middle of the window to stay 8 away from its edges; center is that of the
    // thumb in the window (slider_parts.dart:863-897). Where the box is wider than the window
    // the 8 are multiplied by the indicator's text scale (slider_parts.dart:893, 895).
    Q_INVOKABLE static double indicatorShift(double boxWidth, double center, double windowWidth,
                                             double textScale = 1.0);

    QQuickItem *control() const { return m_input.control(); }
    // A Slider of Qt's templates; the end of its pressed is the end of every press
    void setControl(QQuickItem *control);
    bool isEnabled() const { return m_enabled; }
    void setEnabled(bool enabled);
    // The position of the template
    qreal position() const { return m_position; }
    void setPosition(qreal position);
    qreal division() const { return m_division; }
    void setDivision(qreal division);
    // The thumb goes from step to step under the pointer too: SnapAlways
    bool snaps() const { return m_snaps; }
    void setSnaps(bool snaps);
    // The way of the thumb's center in the control
    qreal travelStart() const { return m_travelStart; }
    void setTravelStart(qreal start);
    qreal travelLength() const { return m_travelLength; }
    void setTravelLength(qreal length);
    // The y of the thumb's center
    qreal middle() const { return m_middle; }
    void setMiddle(qreal middle);
    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);
    // A mouse over the control, and where
    bool isHovered() const { return m_hovered; }
    void setHovered(bool hovered);
    QPointF pointer() const { return m_pointer; }
    void setPointer(const QPointF &pointer);
    bool isFocused() const { return m_focused; }
    void setFocused(bool focused);
    ColorScheme colorScheme() const { return m_colors; }
    void setColorScheme(const ColorScheme &colors);
    qreal clock() const { return m_clock; }
    void setClock(qreal milliseconds);

    bool isAnimating() const { return m_animating; }
    qreal shownPosition() const { return m_placeShown; }
    qreal thumbCenter() const { return m_thumbCenter; }
    qreal elevation() const { return m_elevation; }
    bool isOverlayShown() const { return m_overlayShown; }
    qreal overlayRadius() const { return m_overlayRadius; }
    QColor overlayColor() const { return m_overlayColor; }
    bool isIndicatorShown() const { return m_indicatorShown; }
    qreal indicatorScale() const { return m_indicatorScale; }
    QColor activeTrackColor() const { return m_activeTrackColor; }
    QColor inactiveTrackColor() const { return m_inactiveTrackColor; }
    QColor secondaryTrackColor() const { return m_secondaryTrackColor; }
    QColor activeTickColor() const { return m_activeTickColor; }
    QColor inactiveTickColor() const { return m_inactiveTickColor; }
    QColor thumbColor() const { return m_thumbColor; }

    // What SliderInput tells; x in the control. A finger came down
    void beginPress();
    // and is no tap any more.
    void losePress();
    // _startInteraction (slider.dart:1653-1692)
    void beginInteraction(qreal x);
    // A mouse did something here: the source looks for the thumb with each event, before the
    // press or the release counts (slider.dart:1763-1775)
    void trackPointer(const QPointF &place);
    bool isInteracting() const { return m_interacting; }
    // The template is about to hear of a pointer at x, with last of its release, and has heard
    void beginDelivery(qreal x, bool last);
    void endDelivery();
    // The value went a step
    void endStep();

    // One step of a key or an assistive technology (slider.dart:2072-2106): moved() when the
    // value changes, and ended()
    Q_INVOKABLE void step(int steps, qreal unit);
    // Shows the state of the moment at rest, without a press
    Q_INVOKABLE void settle();

    void classBegin() override { }
    void componentComplete() override;

signals:
    void inputsChanged();
    void clockChanged();
    void animatingChanged();
    void placeChanged();
    void overlayChanged();
    void indicatorChanged();
    void colorsChanged();
    void ended();

private slots:
    void pressedChanged();

private:
    double positionAt(qreal x) const;
    double dragPosition() const;
    void retarget();
    void updateHover();
    void showIndicator();
    void endPress();
    bool write(double value);
    void agree();
    void advancePlace(double elapsed);
    void advance(double elapsed);
    void update();

    SliderInput m_input;

    bool m_complete = false;
    bool m_ready = false;
    bool m_enabled = true;
    qreal m_position = 0.0;
    qreal m_division = 0.0;
    bool m_snaps = false;
    qreal m_travelStart = 0.0;
    qreal m_travelLength = 0.0;
    qreal m_middle = 0.0;
    bool m_mirrored = false;
    bool m_hovered = false;
    QPointF m_pointer;
    bool m_focused = false;
    ColorScheme m_colors;

    qreal m_clock = 0.0;
    AnimationController m_overlay { overlayDuration };
    AnimationController m_indicator { indicatorDuration };
    AnimationController m_enable { enableDuration };
    PressTimer m_pressTimer;
    // The time since the indicator was last called for, negative after leastIndicatorTime
    // (interactionTimer, slider.dart:1682-1690)
    double m_sinceIndicator = -1.0;
    bool m_interacting = false;
    // The template is hearing of a pointer, and it is its release
    bool m_delivering = false;
    bool m_last = false;
    // The app gave the control another value since the pointer did
    bool m_overruled = false;
    // hoveringThumb (slider.dart:1487-1497)
    bool m_onThumb = false;
    // Where the pointer is
    double m_drag = 0.0;
    // The way of the thumb: from, to and the time on it, negative at rest
    double m_shown = 0.0;
    double m_from = 0.0;
    double m_target = 0.0;
    double m_onWay = -1.0;

    bool m_animating = false;
    double m_placeShown = 0.0;
    double m_thumbCenter = 0.0;
    double m_elevation = 1.0;
    bool m_overlayShown = false;
    double m_overlayRadius = 0.0;
    QColor m_overlayColor;
    bool m_indicatorShown = false;
    double m_indicatorScale = 0.0;
    QColor m_activeTrackColor;
    QColor m_inactiveTrackColor;
    QColor m_secondaryTrackColor;
    QColor m_activeTickColor;
    QColor m_inactiveTickColor;
    QColor m_thumbColor;
};

} // namespace Material3
