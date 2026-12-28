// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the state of its NavigationRail and the Column of its
// destinations (navigation_rail.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "motion/animationcontroller.h"
#include "motion/motionclock.h"
#include "wrap/childlayout.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QList>
#include <QtCore/QPointer>

namespace Material3 {

// The destinations of a NavigationRail, one below the other, and nothing an app uses: it may
// change with NavigationRail.qml at any time. NR is navigation_rail.dart.
//
// It is the Column of the destinations (NR:527-564): each as wide as it asks to be, in the
// middle of the column's width, at most as wide as that. Its children are the app's
// destinations, in the order in which they are its children; a Repeater among them makes more.
//
// currentIndex is the source's selectedIndex, -1 or any index without a destination for its
// null: the destination at that index is checked and no other is. One that the user checks
// becomes the current one. When destinations come or go the index stays, as the source's does,
// and names the destination that is at that place then.
//
// extendedProgress is the source's extendedAnimation (NR:403-407, 627-635): it goes from 0 to 1
// in 200 ms along Curves.easeInOut when extended becomes true and back when it becomes false,
// and turns around where it is. A rail that is made extended is so at once (NR:630).
//
// Nothing moves when the number of destinations changes (NR:443-447, 638-641): the extension is
// at its end at once, settled tells the destinations the same (NavigationMotion::settle()), and
// what is changed in the same moment, until its events are handled, is shown at once too. When
// only their order changes, settled is told as well, and the extension goes on. A Repeater whose
// model moves a row tells nobody (childlayout.h): the rail's forceLayout() is for that.
class NavigationRailDestinations : public ChildLayout, private MotionClock::Client
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *rail READ rail WRITE setRail NOTIFY railChanged FINAL)
    Q_PROPERTY(int count READ count NOTIFY orderChanged FINAL)
    Q_PROPERTY(int order READ order NOTIFY orderChanged FINAL)
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentIndexChanged
               FINAL)
    Q_PROPERTY(QQuickItem *currentItem READ currentItem NOTIFY currentItemChanged FINAL)
    Q_PROPERTY(bool extended READ isExtended WRITE setExtended NOTIFY extendedChanged FINAL)
    Q_PROPERTY(qreal extendedProgress READ extendedProgress NOTIFY extendedProgressChanged FINAL)
    QML_ELEMENT

public:
    static constexpr double extendDuration = 200.0; // NR:628, theme.dart:20

    explicit NavigationRailDestinations(QQuickItem *parent = nullptr);

    // Curves.easeInOut (NR:632), which is its own way back
    static double extendedProgressAt(double value);

    // The rail around it, which the destinations ask for its properties
    QQuickItem *rail() const { return m_rail; }
    void setRail(QQuickItem *rail);
    int count() const { return int(m_destinations.size()); }
    // Another number whenever the destinations are others or in another order
    int order() const { return m_order; }
    int currentIndex() const { return m_currentIndex; }
    void setCurrentIndex(int index);
    QQuickItem *currentItem() const { return itemAt(m_currentIndex); }
    bool isExtended() const { return m_extended; }
    void setExtended(bool extended);
    qreal extendedProgress() const;

    // Null and -1 for what there is not
    Q_INVOKABLE QQuickItem *itemAt(int index) const;
    Q_INVOKABLE int indexOf(QQuickItem *item) const;
    // The rail is made (its Component.onCompleted): from the end of this moment on it moves
    Q_INVOKABLE void completed();

signals:
    void railChanged();
    void orderChanged();
    void currentIndexChanged();
    void currentItemChanged();
    void extendedChanged();
    void extendedProgressChanged();
    void settled();

protected:
    void componentComplete() override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    void arrange(const QList<QQuickItem *> &children) override;

private slots:
    void refresh();
    void checkedChanged();

private:
    void advance(double milliseconds) override;
    bool isRunning() const override { return m_extension.running; }
    void settle();
    void checkCurrent();

    QPointer<QQuickItem> m_rail;
    // The destinations among the children, in their order
    QList<QQuickItem *> m_destinations;
    int m_order = 0;
    int m_currentIndex = 0;
    bool m_extended = false;
    bool m_checking = false;
    bool m_ready = false;
    // The calls of completed() that are still to be answered
    int m_moments = 0;
    AnimationController m_extension { extendDuration };
};

} // namespace Material3
