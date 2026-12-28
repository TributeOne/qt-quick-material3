// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what the animations of its Slider and its RangeSlider
// have in common (slider.dart, the state _SliderState and the render object _RenderSlider;
// range_slider.dart, _RangeSliderState and _RenderRangeSlider; slider_parts.dart;
// slider_value_indicator_shape.dart), on the framework's AnimationController and
// CurvedAnimation (Flutter 3.47.9, https://github.com/flutter/flutter:
// animation/animation_controller.dart, animation/animations.dart).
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

// What a slider shows at a moment, and nothing an app uses: Slider.qml and RangeSlider.qml
// give their SliderMotion and RangeSliderMotion the states and a clock and draw what these
// compute. It may change with them at any time.
//
// The clocks of the source (slider.dart:591-604, 1169-1179; range_slider.dart:420-421,
// 1084, 1129):
// - the overlay, the circle around the thumb, 100 ms along fastOutSlowIn, and with it the
//   elevation of the thumb;
// - the value indicator, 100 ms along fastOutSlowIn, shown for at least 500 ms;
// - the change between enabled and disabled, 75 ms along easeInOut;
// - the thumb of a discrete slider, which takes 75 ms along easeInOut to its place, however
//   far that is (slider.dart:1255-1265, range_slider.dart:1164-1178). That of a continuous one
//   is there at once.
//
// Time comes in through the property clock, in whole milliseconds, which an animation of the
// control writes while animating is set. Between two values of it nothing moves.
//
// An interaction is what the source calls active (slider.dart:1581-1636,
// range_slider.dart:1521-1639): from the moment the user begins to change a value with a
// pointer until the pointer is gone, one way or another. During it the thumb is where the
// pointer is, whatever the value becomes meanwhile. ended() comes once after it, after
// everything the control tells of the end.
class SliderMotionBase : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(QQuickItem *control READ control WRITE setControl NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal division READ division WRITE setDivision NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool snaps READ snaps WRITE setSnaps NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal travelStart READ travelStart WRITE setTravelStart NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal travelLength READ travelLength WRITE setTravelLength NOTIFY inputsChanged
               FINAL)
    Q_PROPERTY(qreal middle READ middle WRITE setMiddle NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool hovered READ isHovered WRITE setHovered NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QPointF pointer READ pointer WRITE setPointer NOTIFY inputsChanged FINAL)
    Q_PROPERTY(Material3::ColorScheme colorScheme READ colorScheme WRITE setColorScheme
               NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal clock READ clock WRITE setClock NOTIFY clockChanged FINAL)
    Q_PROPERTY(bool animating READ isAnimating NOTIFY animatingChanged FINAL)
    Q_PROPERTY(qreal overlayRadius READ overlayRadius NOTIFY overlayChanged FINAL)
    Q_PROPERTY(QColor overlayColor READ overlayColor NOTIFY overlayChanged FINAL)
    Q_PROPERTY(bool indicatorShown READ isIndicatorShown NOTIFY indicatorChanged FINAL)
    Q_PROPERTY(qreal indicatorScale READ indicatorScale NOTIFY indicatorChanged FINAL)
    Q_PROPERTY(QColor activeTrackColor READ activeTrackColor NOTIFY colorsChanged FINAL)
    Q_PROPERTY(QColor inactiveTrackColor READ inactiveTrackColor NOTIFY colorsChanged FINAL)
    Q_PROPERTY(QColor activeTickColor READ activeTickColor NOTIFY colorsChanged FINAL)
    Q_PROPERTY(QColor inactiveTickColor READ inactiveTickColor NOTIFY colorsChanged FINAL)
    Q_PROPERTY(QColor thumbColor READ thumbColor NOTIFY colorsChanged FINAL)
    QML_ELEMENT
    QML_UNCREATABLE("What SliderMotion and RangeSliderMotion have in common.")

public:
    // constants.dart:45, slider.dart:651, range_slider.dart:549
    static constexpr double overlayDuration = 100.0;
    static constexpr double indicatorDuration = 100.0; // slider.dart:592, range_slider.dart:421
    static constexpr double enableDuration = 75.0; // slider.dart:591, range_slider.dart:420
    static constexpr double placeDuration = 75.0; // slider.dart:1178, range_slider.dart:1084
    // slider.dart:1179, range_slider.dart:1129
    static constexpr double leastIndicatorTime = 500.0;
    static constexpr double fullOverlayRadius = 24.0; // slider_value_indicator_shape.dart:192

    // The pure parts. Positions are shares of the way from the first value to the last, a
    // division is the share of one step, 0 for a continuous slider.

    // _discretize (slider.dart:1573-1579, range_slider.dart:1509-1515)
    Q_INVOKABLE static double snapped(double position, double division);
    // The number of tick marks on a way of that length, 0 where they would be closer than
    // three of their widths (slider.dart:1817-1824, range_slider.dart:1868-1874;
    // slider_parts.dart:598-604, range_slider_parts.dart:726-729)
    Q_INVOKABLE static int tickCount(double division, double travel);
    // Whether the source paints a tick mark in the color of the active track: it is not
    // beyond the thumb (slider_parts.dart:617-637)
    Q_INVOKABLE static bool tickIsActive(double tick, double shownPosition);
    // fastOutSlowIn of the overlay and the value indicator, easeInOut of the others
    static double curvedAt(double value);
    static double easedAt(double value);
    // How far the box of the value indicator, as wide as it is drawn at the moment, moves
    // towards the middle of the window to stay 8 away from its edges; center is that of the
    // thumb in the window (slider_parts.dart:863-897, slider_value_indicator_shape.dart:389-423).
    // Where the box is wider than the window the 8 are multiplied by the indicator's text
    // scale (slider_parts.dart:893, 895).
    Q_INVOKABLE static double indicatorShift(double boxWidth, double center, double windowWidth,
                                             double textScale = 1.0);

    QQuickItem *control() const { return input().control(); }
    // A Slider or a RangeSlider of Qt's templates; the end of its pressed is the end of every
    // press
    void setControl(QQuickItem *control);
    bool isEnabled() const { return m_enabled; }
    void setEnabled(bool enabled);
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
    ColorScheme colorScheme() const { return m_scheme; }
    void setColorScheme(const ColorScheme &scheme);
    qreal clock() const { return m_clock; }
    void setClock(qreal milliseconds);

    bool isAnimating() const { return m_animating; }
    qreal overlayRadius() const { return m_overlayRadius; }
    QColor overlayColor() const { return m_overlayColor; }
    bool isIndicatorShown() const { return m_indicatorShown; }
    qreal indicatorScale() const { return m_indicatorScale; }
    QColor activeTrackColor() const { return m_colors.activeTrack; }
    QColor inactiveTrackColor() const { return m_colors.inactiveTrack; }
    QColor activeTickColor() const { return m_colors.activeTick; }
    QColor inactiveTickColor() const { return m_colors.inactiveTick; }
    QColor thumbColor() const { return m_colors.thumb; }

    // What the input tells. A finger came down
    void beginPress();
    // and is no tap any more.
    void losePress();
    // A pointer did something here: the source looks for the thumb with each event, before the
    // press or the release counts (slider.dart:1691-1703, range_slider.dart:1665-1680)
    void trackPointer(const QPointF &place);
    bool isInteracting() const { return m_interacting; }
    // _startInteraction (slider.dart:1581-1620, range_slider.dart:1521-1571); x in the control.
    // The value indicator stays for leastIndicatorTime unless the caller says otherwise
    void beginInteraction(qreal x, bool keepIndicator = true);
    // The template is about to hear of a pointer at x, with last of its release, and has heard
    void beginDelivery(qreal x, bool last);
    void endDelivery();
    // The value went a step
    void endStep();
    // A press is over that began no interaction
    virtual void endUnused();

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

protected:
    // The way of a thumb: from, to and the time on it, negative at rest
    struct Place
    {
        // The setter of value (slider.dart:1249-1271, range_slider.dart:1155-1184)
        void go(double to, bool moves);
        void rest(double at);
        void advance(double elapsed);
        bool isMoving() const { return onWay >= 0.0; }

        double shown = 0.0;
        double from = 0.0;
        double target = 0.0;
        double onWay = -1.0;
    };

    struct Colors
    {
        bool operator==(const Colors &other) const
        {
            return activeTrack == other.activeTrack && inactiveTrack == other.inactiveTrack
                    && secondaryTrack == other.secondaryTrack && activeTick == other.activeTick
                    && inactiveTick == other.inactiveTick && thumb == other.thumb
                    && indicator == other.indicator;
        }

        QColor activeTrack;
        QColor inactiveTrack;
        QColor secondaryTrack;
        QColor activeTick;
        QColor inactiveTick;
        QColor thumb;
        QColor indicator = {};
    };

    explicit SliderMotionBase(QObject *parent = nullptr);

    virtual SliderInput &input() = 0;
    const SliderInput &input() const { return const_cast<SliderMotionBase *>(this)->input(); }
    // The objects of the control that have a value, a position, pressed and moved()
    virtual QList<QObject *> nodes() const = 0;
    // and the one that the pointer changes
    virtual QObject *activeNode() const = 0;
    // Gives the template the position of its value where it has another one
    virtual void agree() = 0;
    // The thumbs go to where they belong now
    virtual void retarget() = 0;
    virtual void restPlaces() = 0;
    virtual void advancePlaces(double elapsed) = 0;
    virtual bool placesMove() const = 0;
    // The mouse is over the control or not any more, or a pointer did something at pointer()
    virtual void updateHover(bool pointed) = 0;
    // What update() asks: tell of a new place and of a new overlay, and the colors
    virtual void updatePlaces() = 0;
    virtual void updateOverlay(double radius, double share) = 0;
    virtual Colors colorsAt(double enabled) const = 0;
    // Whether the circle and the value indicator show at rest
    virtual bool overlayRests() const = 0;
    virtual bool indicatorRests() const { return false; }

    // Whether the ways of a discrete slider take their time now
    bool placesTakeTime() const;
    double positionAt(qreal x) const;
    // Where the pointer is, as the thumb shows it
    double dragPosition() const;
    double centerAt(double position) const;
    // The template is not pressed any more, or the pointer has been taken away
    void endPress();
    bool isPressed() const;
    // Gives a node a value as the user's, which leaves a binding of value in place; whether it
    // is a new one
    static bool write(QObject *node, double value);
    double valueAt(double position) const;
    void setOverlay(double radius, const QColor &color);
    void update();

    const ColorScheme &scheme() const { return m_scheme; }

    AnimationController m_overlay { overlayDuration };
    AnimationController m_indicator { indicatorDuration };
    // The time since the indicator was last called for, negative after leastIndicatorTime
    // (interactionTimer, slider.dart:1610-1618, range_slider.dart:1560-1569)
    double m_sinceIndicator = -1.0;
    bool m_interacting = false;
    // The template is hearing of a pointer
    bool m_delivering = false;
    // The app gave the control another value since the pointer did
    bool m_overruled = false;
    // Where the pointer is
    double m_drag = 0.0;

private slots:
    void pressedChanged();

private:
    void advance(double elapsed);

    bool m_complete = false;
    bool m_ready = false;
    bool m_enabled = true;
    qreal m_division = 0.0;
    bool m_snaps = false;
    qreal m_travelStart = 0.0;
    qreal m_travelLength = 0.0;
    qreal m_middle = 0.0;
    bool m_mirrored = false;
    bool m_hovered = false;
    QPointF m_pointer;
    ColorScheme m_scheme;

    qreal m_clock = 0.0;
    AnimationController m_enable { enableDuration };
    PressTimer m_pressTimer;
    // What the template hears of is the pointer's release
    bool m_last = false;

    bool m_animating = false;
    double m_overlayRadius = 0.0;
    QColor m_overlayColor;
    bool m_indicatorShown = false;
    double m_indicatorScale = 0.0;

protected:
    Colors m_colors;
};

} // namespace Material3
