// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what its Stepper shows below the header of a step
// (stepper.dart); and from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): its
// AnimatedCrossFade (widgets/animated_cross_fade.dart) and its AnimatedSize
// (rendering/animated_size.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// The references S are lines of stepper.dart.

#pragma once

#include "motion/animationcontroller.h"
#include "motion/motionclock.h"
#include "stepmotion.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QPointer>

namespace Material3 {

// The box in which the content of a step is seen, and nothing an app uses. The panel, one of its
// children, is as wide as the box and as high as it wants to be.
//
// In a vertical Stepper there is one box for each step (S:849-865). It is as high as its panel
// while it is open and 0 high else, and goes from one to the other in 200 ms along
// fastOutSlowIn, clipped, with the panel at its top. The panel fades in along the last three
// fifths of the way and out in the first three of the way back, which it can turn to at any
// moment, where the height begins its 200 ms anew. A box that closes takes no pointer any more
// (flutter: widgets/animated_cross_fade.dart:378-392), and a panel in a closed one is not
// visible and stays.
//
// In a horizontal one there is one box for all steps (S:988-992), with resting set: always open,
// and another panel is there at once, in the middle of the box, whose height goes to that of
// the panel in the same way. It is clipped only while the panel is higher.
//
// Shown at once is what is there before the first picture, and what changes while nobody sees
// the Stepper. A step that is scrolled out of one in sight goes its way: what is below it moves
// along.
class StepBody : public QQuickItem, private MotionClock::Client
{
    Q_OBJECT
    Q_PROPERTY(bool open READ isOpen WRITE setOpen NOTIFY openChanged FINAL)
    Q_PROPERTY(bool resting MEMBER m_resting NOTIFY restingChanged FINAL)
    Q_PROPERTY(QQuickItem *panel READ panel WRITE setPanel NOTIFY panelChanged FINAL)
    // Which item gets the focus of one in a panel that goes: the header of its step, unless it is
    // disabled. The source gives it to what had it before; Qt would leave the scope without one.
    // A panel that is a StepSlot brings its own, where the box is one for all steps.
    Q_PROPERTY(QQuickItem *header MEMBER m_header NOTIFY headerChanged FINAL)
    QML_ELEMENT

public:
    static constexpr double duration = 200.0; // kThemeAnimationDuration (theme.dart:20)

    explicit StepBody(QQuickItem *parent = nullptr);

    bool isOpen() const { return m_open; }
    void setOpen(bool open);
    QQuickItem *panel() const { return m_panel; }
    void setPanel(QQuickItem *panel);

signals:
    void openChanged();
    void restingChanged();
    void panelChanged();
    void headerChanged();

protected:
    void componentComplete() override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void updatePolish() override;

private:
    void advance(double milliseconds) override;
    bool isRunning() const override { return m_fade.running || m_height.isRunning(); }
    bool moves() const;
    double panelHeight() const;
    void contentChanged();
    void settle();
    void place(double height);
    void keepFocus();
    void shield();

    QPointer<QQuickItem> m_panel;
    QPointer<QQuickItem> m_header;
    // Over the panel while it goes; made with the first way out, a child of this item
    QQuickItem *m_shield = nullptr;
    AnimationController m_fade { duration };
    StepHeight m_height;
    bool m_open = false;
    bool m_resting = false;
    // Until the next frame is prepared: what is shown is there for the first time
    bool m_new = true;
};

// An item of a step as wide as this one, which is as high as it: the content of a Step, or what a
// component makes, the controls. Nothing an app uses.
//
// The item gets its width before its height is asked, and one that is made before its bindings
// are evaluated, so that the texts in it are laid out once. A made item that has a property
// stepIndex, which may be a required one, gets the index of its step (S:618-623). header is that
// of the step, for the StepBody around it.
class StepSlot : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *content READ content WRITE setContent NOTIFY contentChanged FINAL)
    Q_PROPERTY(QQmlComponent *component READ component WRITE setComponent NOTIFY componentChanged
               FINAL)
    Q_PROPERTY(int stepIndex READ stepIndex WRITE setStepIndex NOTIFY stepIndexChanged FINAL)
    Q_PROPERTY(QQuickItem *header MEMBER m_header NOTIFY headerChanged FINAL)
    QML_ELEMENT

public:
    explicit StepSlot(QQuickItem *parent = nullptr);
    ~StepSlot() override;

    QQuickItem *content() const { return m_content; }
    void setContent(QQuickItem *content);
    QQmlComponent *component() const { return m_component; }
    void setComponent(QQmlComponent *component);
    int stepIndex() const { return m_stepIndex; }
    void setStepIndex(int index);
    QQuickItem *header() const { return m_header; }

signals:
    void contentChanged();
    void componentChanged();
    void stepIndexChanged();
    void headerChanged();

protected:
    void componentComplete() override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private:
    void make();
    void layOut();

    QPointer<QQuickItem> m_header;
    QPointer<QQuickItem> m_content;
    QPointer<QQmlComponent> m_component;
    int m_stepIndex = 0;
    // The content is one the component made
    bool m_made = false;
};

} // namespace Material3
