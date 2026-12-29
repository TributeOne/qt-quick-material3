// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): what moves in an
// entry of its Expressive menu when it is selected, and in a group when a mouse comes and goes
// (commonMain/androidx/compose/material3/Menu.kt). Copyright 2022 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include "buttons/cornershapemotion.h"
#include "motion/motionclock.h"
#include "spring/springcontroller.h"

#include <QtQml/qqmlparserstatus.h>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The motion of an entry and of a group of a Menu with Theme.Material3Expressive, and nothing an
// app uses: it may change with MenuItemContainer.qml and MenuGroupSurface.qml at any time. An
// entry and a group have one from the moment they are first shown with that level. M is
// compose material3: Menu.kt.
//
// - The corners. At rest they are restTop and restBottom, those of the place among the others,
//   and while other is true all four are otherRadius: the shape of a selected entry, or that of
//   a group a mouse has left. The way between the two is the fast spatial spring's (M:294-295,
//   2015, 2020), beyond the end too (buttons/cornershapemotion.h). Another place is another
//   shape at once (M:2278, 2304: the key). topRadius and bottomRadius are what is drawn in a
//   box of width and height.
// - fill, from 0 to 1 while filled is true, by the fast effects spring (M:2016-2019): the share
//   of the container color of a selected entry.
// - iconShare and iconOpacity, from 0 to 1 while other is true: the width of an icon that only
//   a selected entry has, by the fast spatial spring, and its opacity, by the fast effects
//   spring (M:2013-2014, 2071-2081). The width goes beyond the end, and is never below nothing.
//
// A change that nobody sees is there at once (motion/itemseen.h); the object is a child of the
// item it moves. The motion scheme is asked when a way begins, and the way ends with it.
class MenuShapeMotion : public QObject, public QQmlParserStatus, private MotionClock::Client
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(qreal restTop READ restTop WRITE setRestTop NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal restBottom READ restBottom WRITE setRestBottom NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal otherRadius READ otherRadius WRITE setOtherRadius NOTIFY inputChanged FINAL)
    Q_PROPERTY(bool other READ isOther WRITE setOther NOTIFY inputChanged FINAL)
    Q_PROPERTY(bool filled READ isFilled WRITE setFilled NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal width READ width WRITE setWidth NOTIFY shownChanged FINAL)
    Q_PROPERTY(qreal height READ height WRITE setHeight NOTIFY shownChanged FINAL)
    Q_PROPERTY(qreal topRadius READ topRadius NOTIFY shownChanged FINAL)
    Q_PROPERTY(qreal bottomRadius READ bottomRadius NOTIFY shownChanged FINAL)
    Q_PROPERTY(qreal fill READ fill NOTIFY shownChanged FINAL)
    Q_PROPERTY(qreal iconShare READ iconShare NOTIFY iconChanged FINAL)
    Q_PROPERTY(qreal iconOpacity READ iconOpacity NOTIFY iconChanged FINAL)
    QML_ELEMENT

public:
    explicit MenuShapeMotion(QObject *parent = nullptr);
    ~MenuShapeMotion() override;

    qreal restTop() const { return m_restTop; }
    void setRestTop(qreal radius);
    qreal restBottom() const { return m_restBottom; }
    void setRestBottom(qreal radius);
    qreal otherRadius() const { return m_otherRadius; }
    void setOtherRadius(qreal radius);
    bool isOther() const { return m_other; }
    void setOther(bool other);
    bool isFilled() const { return m_filled; }
    void setFilled(bool filled);
    qreal width() const { return m_width; }
    void setWidth(qreal width);
    qreal height() const { return m_height; }
    void setHeight(qreal height);

    qreal topRadius() const { return m_corners.shown().radiiIn(m_width, m_height)[0]; }
    qreal bottomRadius() const { return m_corners.shown().radiiIn(m_width, m_height)[2]; }
    qreal fill() const { return qBound(0.0, m_fill.value(), 1.0); }
    qreal iconShare() const { return qMax(0.0, m_iconShare.value()); }
    qreal iconOpacity() const { return qBound(0.0, m_iconOpacity.value(), 1.0); }

    void classBegin() override { }
    void componentComplete() override;

signals:
    void inputChanged();
    void shownChanged();
    // Not with width and height: the entry's implicit width follows iconShare, so in a layout
    // the width would change what it follows from
    void iconChanged();

private:
    void advance(double milliseconds) override;
    bool isRunning() const override;
    CornerShape shape() const;
    bool moves() const;
    void place();
    void aim(SpringController &controller, double target, int role);

    bool m_complete = false;
    qreal m_restTop = 0.0;
    qreal m_restBottom = 0.0;
    qreal m_otherRadius = 0.0;
    bool m_other = false;
    bool m_filled = false;
    qreal m_width = 0.0;
    qreal m_height = 0.0;
    CornerShapeMotion m_corners;
    SpringController m_fill;
    SpringController m_iconShare;
    SpringController m_iconOpacity;
};

} // namespace Material3
