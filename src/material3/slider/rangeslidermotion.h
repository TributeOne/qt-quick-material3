// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what its RangeSlider paints at a moment
// (range_slider.dart, the state _RangeSliderState and the render object _RenderRangeSlider;
// range_slider_parts.dart) with its default look (range_slider.dart:2274-2346).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "rangesliderinput.h"
#include "slidermotionbase.h"

namespace Material3 {

// What the RangeSlider shows at a moment (slidermotionbase.h), and which thumb the user means.
// The one that was changed last is above the other.
//
// started() comes when an interaction begins, before the value changes, and ended() after it.
// A step of a key or an assistive technology tells neither, as in the source
// (range_slider.dart:616-631, 2157-2181).
class RangeSliderMotion : public SliderMotionBase
{
    Q_OBJECT
    Q_PROPERTY(qreal firstPosition READ firstPosition WRITE setFirstPosition NOTIFY inputsChanged
               FINAL)
    Q_PROPERTY(qreal secondPosition READ secondPosition WRITE setSecondPosition
               NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QQuickItem *firstThumb READ firstThumb WRITE setFirstThumb NOTIFY inputsChanged
               FINAL)
    Q_PROPERTY(QQuickItem *secondThumb READ secondThumb WRITE setSecondThumb NOTIFY inputsChanged
               FINAL)
    Q_PROPERTY(qreal firstShown READ firstShown NOTIFY placeChanged FINAL)
    Q_PROPERTY(qreal secondShown READ secondShown NOTIFY placeChanged FINAL)
    Q_PROPERTY(qreal firstCenter READ firstCenter NOTIFY placeChanged FINAL)
    Q_PROPERTY(qreal secondCenter READ secondCenter NOTIFY placeChanged FINAL)
    Q_PROPERTY(bool firstOnTop READ isFirstOnTop NOTIFY overlayChanged FINAL)
    Q_PROPERTY(bool firstOverlayShown READ isFirstOverlayShown NOTIFY overlayChanged FINAL)
    Q_PROPERTY(bool secondOverlayShown READ isSecondOverlayShown NOTIFY overlayChanged FINAL)
    Q_PROPERTY(Thumb focusShown READ focusShown NOTIFY overlayChanged FINAL)
    Q_PROPERTY(qreal firstElevation READ firstElevation NOTIFY overlayChanged FINAL)
    Q_PROPERTY(qreal secondElevation READ secondElevation NOTIFY overlayChanged FINAL)
    Q_PROPERTY(QColor indicatorColor READ indicatorColor NOTIFY colorsChanged FINAL)
    QML_ELEMENT

public:
    enum Thumb { NoThumb, FirstThumb, SecondThumb };
    Q_ENUM(Thumb)

    // How close the thumbs come in a drag (range_slider.dart:1150-1151, 2345)
    static constexpr double leastSeparation = 8.0;

    // The thumb a pointer means: the nearest one, and with both of them within 24 pixels the
    // one in the direction of the movement, none without one (range_slider.dart:717-754). As
    // in the source the pixels are measured on the width of the whole slider.
    static Thumb select(double first, double second, double tap, double width, double movement,
                        bool mirrored);
    // The value after one step of a key or an assistive technology, with unit for a continuous
    // slider. A step that would bring the thumbs too close is none
    // (range_slider.dart:2183-2207).
    static double stepped(double first, double second, Thumb thumb, bool up, double division,
                          double unit, double separation);
    // The color of a value indicator (range_slider.dart:789-795)
    static QColor indicatorColorOf(const ColorScheme &scheme);

    explicit RangeSliderMotion(QObject *parent = nullptr);

    // The positions of the template
    qreal firstPosition() const { return m_first.position; }
    void setFirstPosition(qreal position) { setPosition(FirstThumb, position); }
    qreal secondPosition() const { return m_second.position; }
    void setSecondPosition(qreal position) { setPosition(SecondThumb, position); }
    // The handles, which have the focus
    QQuickItem *firstThumb() const { return m_first.item; }
    void setFirstThumb(QQuickItem *item) { setItem(m_first, item); }
    QQuickItem *secondThumb() const { return m_second.item; }
    void setSecondThumb(QQuickItem *item) { setItem(m_second, item); }

    qreal firstShown() const { return m_first.placeShown; }
    qreal secondShown() const { return m_second.placeShown; }
    qreal firstCenter() const { return m_first.center; }
    qreal secondCenter() const { return m_second.center; }
    bool isFirstOnTop() const { return m_firstOnTop; }
    bool isFirstOverlayShown() const { return m_first.overlayShown; }
    bool isSecondOverlayShown() const { return m_second.overlayShown; }
    Thumb focusShown() const { return m_focusDrawn; }
    qreal firstElevation() const { return m_first.elevation; }
    qreal secondElevation() const { return m_second.elevation; }
    QColor indicatorColor() const { return m_colors.indicator; }

    // What the input tells, x in the control. The focus shows after a mouse and a key, not
    // after a finger (flutter: widgets/focus_manager.dart, FocusHighlightMode)
    void showFocus(bool shows);
    // A finger came down: the nearest thumb is pressed
    void pressNearest(qreal x);
    // The interaction begins if one thumb is meant, and it takes the focus
    // (range_slider.dart:1521-1571)
    bool begin(qreal x);
    // The same for a move, which may decide between the thumbs (range_slider.dart:1580-1605)
    bool beginAlong(qreal x, double movement);
    // The press is gone, and no thumb had been chosen
    void loseUnchosen();
    // The x that keeps the thumbs apart
    qreal apart(qreal x) const;

    // Reverses the circle, that of a mouse over a thumb too, whether a thumb was chosen or not
    // (range_slider.dart:1624-1639); a Slider does so only after an interaction
    void endUnused() override;

    // One step of a key or an assistive technology: moved() when the value changes
    Q_INVOKABLE void step(Material3::RangeSliderMotion::Thumb thumb, bool up, qreal unit);
    // The same for the thumb with the focus, and whether there is one
    Q_INVOKABLE bool stepFocused(bool up, qreal unit);

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void started();

protected:
    SliderInput &input() override { return m_input; }
    QList<QObject *> nodes() const override;
    QObject *activeNode() const override { return node(m_held); }
    void agree() override;
    void retarget() override;
    void restPlaces() override;
    void advancePlaces(double elapsed) override;
    bool placesMove() const override;
    void updateHover(bool pointed) override;
    void updatePlaces() override;
    void updateOverlay(double radius, double share) override;
    Colors colorsAt(double enabled) const override;
    bool overlayRests() const override;

private:
    // One of the two
    struct Side
    {
        double position = 0.0;
        QPointer<QQuickItem> item;
        Place place;
        // A pointer is over its circle: hoveringStartThumb, hoveringEndThumb
        // (range_slider.dart:1356-1367)
        bool pointedAt = false;

        double placeShown = 0.0;
        double center = 0.0;
        bool overlayShown = false;
        double elevation = 1.0;
    };

    QObject *node(Thumb thumb) const;
    void setPosition(Thumb thumb, qreal position);
    void setItem(Side &side, QQuickItem *item);
    Thumb thumbAt(qreal x, double movement) const;
    void press(Thumb thumb);
    bool startWith(Thumb thumb, qreal x, bool drag);
    double separation() const;

    RangeSliderInput m_input;
    Side m_first;
    Side m_second;
    // The one that is pressed in the template
    Thumb m_held = NoThumb;
    // _hovering, hoveringStartThumb and hoveringEndThumb when the overlay was last asked
    struct Hover
    {
        bool operator==(const Hover &other) const
        {
            return hovered == other.hovered && first == other.first && second == other.second;
        }

        bool hovered = false;
        bool first = false;
        bool second = false;
    } m_hover;
    // _lastThumbSelection: none again after a press that chose none
    Thumb m_selected = NoThumb;
    // The one with the focus, and whether it shows
    Thumb m_focused = NoThumb;
    bool m_showsFocus = false;

    bool m_firstOnTop = false;
    Thumb m_focusDrawn = NoThumb;
};

} // namespace Material3
