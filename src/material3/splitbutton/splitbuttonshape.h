// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the shapes of
// the two buttons of its split button and which of them a state has
// (commonMain/androidx/compose/material3/SplitButton.kt), and by how much the content of a
// button whose two sides have other corners is moved
// (commonMain/androidx/compose/material3/HorizontalCenterOptically.kt,
// commonMain/androidx/compose/material3/internal/AnimatedShape.kt). Copyright 2024 The
// Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: SB is compose material3: SplitButton.kt, HC compose material3:
// HorizontalCenterOptically.kt, AS compose material3: internal/AnimatedShape.kt.

#pragma once

#include "buttons/cornershapemotion.h"
#include "motion/motionclock.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The shape of one of the two buttons of a SplitButton at a moment, and nothing an app uses:
// SplitButtonPart.qml makes one and binds the corners of its container to it.
//
// - The leading button has full corners at its start and the inner corner at its end, the
//   trailing button the other way round (SB:424-425, 466-467). Pressed, the inner corners are
//   the pressed ones (SB:455-463, 494-502); the checked trailing button is a circle, full
//   all round (SB:427), and pressed comes before checked (SB:1323-1328).
// - From one shape to the next it goes as the origin's shape state does (AS:47-122;
//   buttons/cornershapemotion.h), by the default effects spring of the motion scheme of the
//   theme around it (SB:697, 777, 889; Springs::motionScheme()), asked when a way begins, in
//   both levels of the style.
// - What it is made with is there at once, and so is a change that nobody sees
//   (motion/itemseen.h).
// - opticalOffset: by how much the content is moved towards the end, 0.11 of the difference
//   between the mean corner of the start side and that of the end side, each corner no more
//   than half the height (AS:140-151; HC:93). The origin moves the content of the trailing
//   button so (SB:804-828, 930-954) and keeps it within its paddings, which no offset there
//   is comes near.
// - The four radii are those of a Rectangle: in a mirrored layout the start is the right
//   side.
class SplitButtonShape : public QObject, public QQmlParserStatus, private MotionClock::Client
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(bool trailing READ isTrailing WRITE setTrailing NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal innerCorner READ innerCorner WRITE setInnerCorner NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal pressedInnerCorner READ pressedInnerCorner WRITE setPressedInnerCorner
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(bool pressed READ isPressed WRITE setPressed NOTIFY inputChanged FINAL)
    Q_PROPERTY(bool checked READ isChecked WRITE setChecked NOTIFY inputChanged FINAL)
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY shownChanged FINAL)
    Q_PROPERTY(qreal width READ width WRITE setWidth NOTIFY shownChanged FINAL)
    Q_PROPERTY(qreal height READ height WRITE setHeight NOTIFY shownChanged FINAL)
    Q_PROPERTY(qreal topLeftRadius READ topLeftRadius NOTIFY shownChanged FINAL)
    Q_PROPERTY(qreal topRightRadius READ topRightRadius NOTIFY shownChanged FINAL)
    Q_PROPERTY(qreal bottomLeftRadius READ bottomLeftRadius NOTIFY shownChanged FINAL)
    Q_PROPERTY(qreal bottomRightRadius READ bottomRightRadius NOTIFY shownChanged FINAL)
    Q_PROPERTY(qreal opticalOffset READ opticalOffset NOTIFY shownChanged FINAL)
    Q_PROPERTY(bool running READ isMoving NOTIFY runningChanged FINAL)
    QML_ELEMENT

public:
    explicit SplitButtonShape(QObject *parent = nullptr);
    ~SplitButtonShape() override;

    // The shape of a state (SB:424-427, 455-467, 494-502, 1323-1328)
    static CornerShape shapeOf(bool trailing, double innerCorner, double pressedInnerCorner,
                               bool pressed, bool checked);
    // shape.offset() (AS:140-151)
    static double opticalOffsetOf(const CornerShape &shape, double width, double height);

    bool isTrailing() const { return m_trailing; }
    void setTrailing(bool trailing);
    qreal innerCorner() const { return m_innerCorner; }
    void setInnerCorner(qreal corner);
    qreal pressedInnerCorner() const { return m_pressedInnerCorner; }
    void setPressedInnerCorner(qreal corner);
    bool isPressed() const { return m_pressed; }
    void setPressed(bool pressed);
    bool isChecked() const { return m_checked; }
    void setChecked(bool checked);
    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);
    qreal width() const { return m_width; }
    void setWidth(qreal width);
    qreal height() const { return m_height; }
    void setHeight(qreal height);

    qreal topLeftRadius() const { return radius(m_mirrored ? 1 : 0); }
    qreal topRightRadius() const { return radius(m_mirrored ? 0 : 1); }
    qreal bottomRightRadius() const { return radius(m_mirrored ? 3 : 2); }
    qreal bottomLeftRadius() const { return radius(m_mirrored ? 2 : 3); }
    qreal opticalOffset() const;
    bool isMoving() const { return m_motion.isRunning(); }

    void classBegin() override { }
    void componentComplete() override;

signals:
    void inputChanged();
    void shownChanged();
    void runningChanged();

private:
    void advance(double milliseconds) override;
    bool isRunning() const override;
    // top start, top end, bottom end, bottom start
    qreal radius(int corner) const;
    void follow();

    bool m_complete = false;
    bool m_trailing = false;
    qreal m_innerCorner = 0.0;
    qreal m_pressedInnerCorner = 0.0;
    bool m_pressed = false;
    bool m_checked = false;
    bool m_mirrored = false;
    qreal m_width = 0.0;
    qreal m_height = 0.0;
    bool m_wasRunning = false;
    CornerShapeMotion m_motion;
};

} // namespace Material3
