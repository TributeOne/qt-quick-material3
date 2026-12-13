// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): what its
// RawScrollbarState shows and when (widgets/scrollbar.dart), with the numbers of the Material
// library's Scrollbar (the package material_ui 1.13.0, https://github.com/flutter/packages:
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

// What a scroll bar shows at a moment, and nothing an app uses: the background of
// ScrollIndicator. It reads the control it is given.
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
class ScrollbarLook : public QQuickItem, private MotionClock::Client
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *bar READ bar WRITE setBar NOTIFY barChanged FINAL)
    Q_PROPERTY(QQuickItem *thumbItem READ thumbItem NOTIFY partsChanged FINAL)
    QML_ELEMENT

public:
    // The times of the fade and of the wait before it, in milliseconds (MS:17-18; CS:18-19)
    static constexpr double fadeDuration = 300.0;
    static constexpr double cupertinoFadeDuration = 250.0;
    static constexpr int timeToFade = 600;
    static constexpr int cupertinoTimeToFade = 1200;

    explicit ScrollbarLook(QQuickItem *parent = nullptr);
    ~ScrollbarLook() override;

    // The control: a ScrollIndicator of Qt's templates
    QQuickItem *bar() const { return m_bar; }
    void setBar(QQuickItem *bar);

    // Null until it is first seen
    QQuickItem *thumbItem() const { return m_thumb; }

signals:
    void barChanged();
    void partsChanged();

protected:
    void componentComplete() override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void updatePolish() override;

private slots:
    void activeChange();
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
    Scrollbar::Metrics metrics() const;
    Scrollbar::Geometry barGeometry() const;
    QMarginsF insets() const;

    bool isHeld() const { return m_active; }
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
    std::unique_ptr<QPauseAnimation> m_wait;
    AnimationController m_fade { fadeDuration };
    Scrollbar::Shape m_shape;
    // Where the list was at the last look, and whether position changed since
    double m_place = 0.0;
    bool m_known = false;
    bool m_moved = false;
    bool m_scrollable = false;
    bool m_active = false;
};

} // namespace Material3
