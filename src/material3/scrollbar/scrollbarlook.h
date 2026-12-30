// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): what its
// RawScrollbarState shows and when (widgets/scrollbar.dart), with the numbers of the Material
// library's Scrollbar (the package material_ui 1.14.0, https://github.com/flutter/packages:
// scrollbar.dart) and of the CupertinoScrollbar it shows on iOS (the package cupertino_ui
// 1.1.8, same repository: scrollbar.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: SB is flutter: widgets/scrollbar.dart, MS the scrollbar.dart of
// material_ui, CS that of cupertino_ui.

#pragma once

#include "motion/animationcontroller.h"
#include "motion/motionclock.h"
#include "scrollbargeometry.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QPauseAnimation>
#include <QtCore/QPointer>

#include <memory>

namespace Material3 {

class ScrollbarInput;

// What a scroll bar shows at a moment, and nothing an app uses: the background of
// ScrollIndicator and of ScrollBar. It reads the control it is given, also what only a
// ScrollBar has (policy, interactive).
//
// - The control's size and position say where the list is. position is not kept between 0 and
//   1 - size by Qt while the list is past an end, so the thumb can become shorter there.
// - The bar comes with active, which Qt sets while a Flickable moves and which an app's own
//   scroller may write, and with every movement of the list whoever causes it, as the
//   source's does (SB:1958-1964): a contentY written by the app does not make a Flickable
//   move in Qt's sense. That the content or the view becomes larger is no movement. It goes
//   some time after the last one (SB:1611-1619).
// - What it shows is made when it is first seen, and is laid out once per frame and only
//   while it is seen. The wait is a QPauseAnimation, for which Qt stops the animation driver
//   while nothing else runs: no frame is drawn for it, and a test can step it.
// - The presses of a ScrollBar are taken by a ScrollbarInput (scrollbarinput.h), which is there
//   while the bar is seen. Where an app gives the bar a contentItem of its own, everything is
//   Qt's: there is no thumb here, and the template takes the presses for that item.
class ScrollbarLook : public QQuickItem, private MotionClock::Client
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *bar READ bar WRITE setBar NOTIFY barChanged FINAL)
    Q_PROPERTY(bool trackVisibility READ trackVisibility WRITE setTrackVisibility
               NOTIFY trackVisibilityChanged FINAL)
    Q_PROPERTY(bool pointerHovers READ pointerHovers WRITE setPointerHovers
               NOTIFY pointerChanged FINAL)
    Q_PROPERTY(QPointF pointerPlace READ pointerPlace WRITE setPointerPlace
               NOTIFY pointerChanged FINAL)
    Q_PROPERTY(bool ignoresInsets READ ignoresInsets WRITE setIgnoresInsets
               NOTIFY ignoresInsetsChanged FINAL)
    Q_PROPERTY(QQuickItem *thumbItem READ thumbItem NOTIFY partsChanged FINAL)
    Q_PROPERTY(QQuickItem *trackItem READ trackItem NOTIFY partsChanged FINAL)
    QML_ELEMENT

public:
    // The times of the fade and of the wait before it, in milliseconds (MS:17-18; CS:18-19)
    static constexpr double fadeDuration = 300.0;
    static constexpr double cupertinoFadeDuration = 250.0;
    static constexpr int timeToFade = 600;
    static constexpr int cupertinoTimeToFade = 1200;
    // The way to the color of a hover, and that to the thicker thumb of iOS (MS:345; CS:20)
    static constexpr double hoverDuration = 200.0;
    static constexpr double growDuration = 100.0;

    explicit ScrollbarLook(QQuickItem *parent = nullptr);
    ~ScrollbarLook() override;

    // The control: a ScrollIndicator or a ScrollBar of Qt's templates
    QQuickItem *bar() const { return m_bar; }
    void setBar(QQuickItem *bar);

    // Whether a bar that always shows has a track (Scrollbar.trackVisibility; MS:246-249)
    bool trackVisibility() const { return m_trackVisibility; }
    void setTrackVisibility(bool visible);

    // A mouse over the parent of the bar, and where, in the parent's coordinates
    bool pointerHovers() const { return m_pointerHovers; }
    void setPointerHovers(bool hovers);
    QPointF pointerPlace() const { return m_pointerPlace; }
    void setPointerPlace(const QPointF &place);

    // Whether the bar lies below the window's insets as if there were none, for the bars of the
    // menus: the source gives them a MediaQuery without padding (menu_anchor.dart:3731-3741)
    bool ignoresInsets() const { return m_ignoresInsets; }
    void setIgnoresInsets(bool ignores);

    // Null until they are first seen
    QQuickItem *thumbItem() const { return m_thumb; }
    QQuickItem *trackItem() const { return m_track; }

    // For ScrollbarInput. A press on the thumb, which makes that of iOS thicker, and a drag
    void setGrabbed(bool grabbed);
    void setDragged(bool dragged);
    bool isVertical() const;
    bool isCupertino() const { return m_theme->platform() == Theme::IOS; }
    Scrollbar::Metrics metrics() const;
    Scrollbar::Geometry barGeometry() const;

signals:
    void barChanged();
    void trackVisibilityChanged();
    void pointerChanged();
    void ignoresInsetsChanged();
    void partsChanged();

protected:
    void componentComplete() override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void updatePolish() override;

private slots:
    void activeChange();
    void policyChange();
    void interactiveChange();
    void positionChange();
    void sizeChange();
    void mirroredChange();
    void platformChange();
    void colorsChange();
    void insetsChange();

private:
    void advance(double milliseconds) override;
    bool isRunning() const override;

    Qt::Edge edge() const;
    QMarginsF insets() const;
    Scrollbar::Shape currentShape() const;
    // A bar that shows its track when it stays (MS:246-249); iOS knows none
    bool hasTrack() const { return m_trackVisibility && !isCupertino(); }
    bool isInteractive() const;
    bool hasOwnContent() const;

    bool isHeld() const { return m_alwaysOn || m_active || m_hovered || m_grabbed || m_dragged; }
    void holdChange(bool wasHeld);
    void updateHover();
    void show();
    void hideLater();
    void hide();
    void showOpacity();
    bool isSeen() const { return m_fade.value > 0.0 || m_fade.running; }
    void makeParts();
    void layOut();

    QPointer<QQuickItem> m_bar;
    QPointer<Theme> m_theme;
    QPointer<QQuickItem> m_thumb;
    QPointer<QQuickItem> m_track;
    QPointer<ScrollbarInput> m_input;
    std::unique_ptr<QPauseAnimation> m_wait;
    AnimationController m_fade { fadeDuration };
    AnimationController m_hover { hoverDuration };
    AnimationController m_growth { growDuration };
    Scrollbar::Shape m_shape;
    // Where the list was at the last look, and whether position changed since
    double m_place = 0.0;
    bool m_known = false;
    bool m_moved = false;
    bool m_scrollable = false;
    bool m_active = false;
    bool m_alwaysOn = false;
    bool m_alwaysOff = false;
    bool m_trackVisibility = false;
    bool m_ignoresInsets = false;
    bool m_pointerHovers = false;
    QPointF m_pointerPlace;
    bool m_hovered = false;
    bool m_grabbed = false;
    bool m_dragged = false;
};

} // namespace Material3
