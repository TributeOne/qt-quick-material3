// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the extents,
// the floating, the snap and the stretch of its SliverPersistentHeader
// (rendering/sliver_persistent_header.dart, widgets/sliver_persistent_header.dart), with the
// numbers of the SliverAppBar of Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages; app_bar.dart).
// Copyright 2014 The Flutter Authors, Copyright 2013 The Flutter Authors. Used under the BSD
// 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of
// this project (BSD-3-Clause, see LICENSE).
//
// Short references: PH is flutter: rendering/sliver_persistent_header.dart, WPH is flutter:
// widgets/sliver_persistent_header.dart, AB is app_bar.dart.

#pragma once

#include "motion/motionclock.h"
#include "reveal/flickablevelocity_p.h"
#include "spring/springcontroller.h"

#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtQml/QQmlParserStatus>
#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>

class QEventPoint;
class QPointingDevice;

namespace Material3 {

// How high a SliverAppBar is and where it stands while its list scrolls, and nothing an app
// uses.
//
// The source's bar is a sliver: a part of the scroll view, before the list's own slivers, with
// a scroll extent of maxExtent. QML has no slivers. What stands for one here is the top margin
// of the Flickable: this object sets it to maxExtent, so that the content begins below the
// expanded bar and the scroll range is longer by the bar, and the bar lies over the margin, in a
// child of the Flickable (and not of its content), at a place and in a height that follow
// from the scroll offset. That child is a box as large as the Flickable. It cuts the bar off
// at the list's edges, for the eye and for presses, as the source's viewport does whatever is in it
// (widgets/scroll_view.dart:129), without a clip of the whole list, which is the app's to set. It
// clips only while the bar reaches over an edge, which costs a clip node and the batches of the
// drawing around it, and is hidden with the bar while that is out of sight.
//
// The other way, a bar above the Flickable that takes its height from
// it, would move the content twice, by the scroll and by the bar that gets lower. As a child of
// the Flickable the bar also lets a drag that begins on it scroll the list: a Flickable filters
// the presses of its children.
//
// The scroll offset is the way of the content from the place where the whole margin shows. The
// offset is kept when maxExtent changes (the window's inset comes, the bar gets another
// height), as the source's viewport keeps its pixels. A Flickable whose contentY is written ends
// its fling, so such a change does that too, where the source goes on. When the Flickable counts
// its content from elsewhere (originY), the offset stays also, and only the content's own steps
// are steps of the bar.
//
// - pinned: the bar gets lower down to minExtent and stays (PH:420-445). Neither pinned nor
//   floating: it gets lower and then goes up with the content (PH:365-389). floating: it comes
//   back as soon as the user scrolls back, whatever the offset is (PH:650-689), and goes up
//   beyond minExtent unless it is pinned too (PH:811-835).
// - snap, with floating: when the scrolling ends with the bar in part on its way, it goes the
//   rest of the way it was going, in 200 ms by easeOut (AB:2079-2087, PH:623-641), and stops
//   when a scroll begins (PH:645-647, WPH:229-244). A finger that comes down on a list that is
//   still flung holds the bar too, until it is lifted, where the source's bar goes on below it
//   (flutter: widgets/scroll_activity.dart:233): a Flickable is moving until then. With Material 3
//   Expressive it goes there by the default effects spring, from rest (compose material3:
//   AppBar.kt:1539-1540, 3574-3585); where it goes stays the source's rule. A finger that has not
//   moved for more than 40 ms when it is lifted has stopped (FlickableVelocity), and the bar goes
//   from there at once. Flickable flings its content all the same: it looks only for how long it
//   had no event, and not for less than 100 ms (Qt 6.11.3: qquickflickable.cpp:1480, 1499). So the
//   bar has it forget the speed of that finger before the lift, and what the app, a wheel or a
//   touch pad moves is not touched. A list whose bar does not snap goes on as Flickable has it.
// - stretch: the bar is higher by what the content is pulled over its start (PH:243-246), and
//   stretchTriggered() comes when that reaches stretchTriggerOffset (PH:255-261).
//
// scrolling tells whether the user scrolls, by a finger, a fling or a wheel. Unless it is set it
// is the Flickable's movingVertically. A content that an app moves by writing contentY is not
// scrolled by the user: a floating bar goes away with it and does not come back (PH:661-675).
class SliverPersistentHeader : public QObject, public QQmlParserStatus, private MotionClock::Client
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    // The Flickable, and the item that lies over it
    Q_PROPERTY(QQuickItem *scrollTarget READ scrollTarget WRITE setScrollTarget
               NOTIFY scrollTargetChanged FINAL)
    Q_PROPERTY(QQuickItem *header READ header WRITE setHeader NOTIFY headerChanged FINAL)
    Q_PROPERTY(qreal minExtent READ minExtent WRITE setMinExtent NOTIFY minExtentChanged FINAL)
    Q_PROPERTY(qreal maxExtent READ maxExtent WRITE setMaxExtent NOTIFY maxExtentChanged FINAL)
    Q_PROPERTY(bool pinned READ isPinned WRITE setPinned NOTIFY modeChanged FINAL)
    Q_PROPERTY(bool floating READ isFloating WRITE setFloating NOTIFY modeChanged FINAL)
    Q_PROPERTY(bool snap READ snaps WRITE setSnap NOTIFY modeChanged FINAL)
    Q_PROPERTY(bool stretch READ stretches WRITE setStretch NOTIFY modeChanged FINAL)
    Q_PROPERTY(qreal stretchTriggerOffset MEMBER m_stretchTriggerOffset
               NOTIFY stretchTriggerOffsetChanged FINAL)
    Q_PROPERTY(bool scrolling READ isScrolling WRITE setScrolling RESET resetScrolling
               NOTIFY scrollingChanged FINAL)
    // What follows: how much of the bar is scrolled away, whether it lies over content that is
    // scrolled below it, how far it is stretched, its height without that and its place
    Q_PROPERTY(qreal shrinkOffset READ shrinkOffset NOTIFY moved FINAL)
    Q_PROPERTY(bool overlapsContent READ overlapsContent NOTIFY moved FINAL)
    Q_PROPERTY(qreal stretchOffset READ stretchOffset NOTIFY moved FINAL)
    Q_PROPERTY(qreal currentExtent READ currentExtent NOTIFY moved FINAL)
    Q_PROPERTY(qreal position READ position NOTIFY moved FINAL)
    QML_ELEMENT

public:
    static constexpr double snapDuration = 200.0; // AB:2083

    // What the scrolling makes of a bar (performLayout() of the four headers, PH:386-836)
    struct Geometry
    {
        double shrinkOffset = 0.0;
        bool overlapsContent = false;
        double stretchOffset = 0.0;
        double currentExtent = 0.0;
        double position = 0.0;

        bool operator==(const Geometry &other) const
        {
            return shrinkOffset == other.shrinkOffset && overlapsContent == other.overlapsContent
                    && stretchOffset == other.stretchOffset && currentExtent == other.currentExtent
                    && position == other.position;
        }
    };
    // offset: how far the content is scrolled, below 0 where it is pulled over its start;
    // effectiveOffset: how far the bar is, the same unless it floats
    static Geometry geometry(double offset, double effectiveOffset, double minExtent,
                             double maxExtent, bool pinned, bool stretch);
    // The effective offset of a floating bar after a step from lastOffset to offset
    // (PH:653-683)
    static double floated(double effectiveOffset, double lastOffset, double offset,
                          double maxExtent, bool allowExpansion);
    // The opacity of what is in a toolbar whose toolbarOpacity this is: Interval(0.25, 1.0,
    // curve: Curves.fastOutSlowIn) (AB:1013-1018)
    Q_INVOKABLE static qreal contentOpacity(qreal toolbarOpacity);

    explicit SliverPersistentHeader(QObject *parent = nullptr);
    ~SliverPersistentHeader() override;

    QQuickItem *scrollTarget() const { return m_target; }
    void setScrollTarget(QQuickItem *target);
    QQuickItem *header() const { return m_header; }
    void setHeader(QQuickItem *header);
    qreal minExtent() const { return m_minExtent; }
    void setMinExtent(qreal extent);
    qreal maxExtent() const { return m_maxExtent; }
    void setMaxExtent(qreal extent);
    bool isPinned() const { return m_pinned; }
    void setPinned(bool pinned);
    bool isFloating() const { return m_floating; }
    void setFloating(bool floating);
    bool snaps() const { return m_snap; }
    void setSnap(bool snap);
    bool stretches() const { return m_stretch; }
    void setStretch(bool stretch);
    bool isScrolling() const { return m_scrolling; }
    void setScrolling(bool scrolling);
    void resetScrolling();

    qreal shrinkOffset() const { return m_geometry.shrinkOffset; }
    bool overlapsContent() const { return m_geometry.overlapsContent; }
    qreal stretchOffset() const { return m_geometry.stretchOffset; }
    qreal currentExtent() const { return m_geometry.currentExtent; }
    qreal position() const { return m_geometry.position; }

    void classBegin() override { }
    void componentComplete() override;
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void scrollTargetChanged();
    void headerChanged();
    void minExtentChanged();
    void maxExtentChanged();
    void modeChanged();
    void stretchTriggerOffsetChanged();
    void scrollingChanged();
    void moved();
    void stretchTriggered();

private slots:
    void readPlace();
    void readOrigin();
    void readMovement();
    void readMargin();
    void placeBox();

private:
    enum Direction { Idle, Forward, Reverse }; // ScrollDirection

    void advance(double milliseconds) override;
    bool isRunning() const override;

    void attach();
    void detach();
    // Whether this is the bar that came to the list last: its margin is the list's
    bool holdsTheList() const;
    void placeMargin();
    // Tells Reveal how much of the list the bar covers wherever that stands: a pinned one its
    // minExtent, another one nothing, also while it shows (PH:441, 831, 588-595). Of two bars
    // only the one that holds the list tells
    void tellCovered();
    // How far the content is from the place where the whole margin shows
    double rawOffset() const;
    // The same within the range that can be scrolled
    double offsetInRange() const;
    void layout();
    void changeScrolling(bool scrolling);
    // The window of the list, while the bar belongs to it
    void watchWindow();
    // Keeps the last movement of each finger that is down
    void followFingers(QPointerEvent *event);
    // Whether the finger of this lift drags the content and has rested before
    bool fingerRested(const QEventPoint &point, quint64 time) const;
    void startSnap();
    void stopSnap();

    QPointer<QQuickItem> m_target;
    QPointer<QQuickItem> m_header;
    qreal m_minExtent = 0.0;
    qreal m_maxExtent = 0.0;
    bool m_pinned = false;
    bool m_floating = false;
    bool m_snap = false;
    bool m_stretch = false;
    qreal m_stretchTriggerOffset = 100.0; // AB:1622
    // Whether scrolling comes from the app
    bool m_told = false;
    bool m_scrolling = false;

    bool m_complete = false;
    bool m_attached = false;
    // The margin is being placed: what the Flickable tells meanwhile is no scrolling
    bool m_placing = false;
    qreal m_marginBefore = 0.0;
    QPointer<QQuickItem> m_parentBefore;

    double m_rawOffset = 0.0;
    double m_inRange = 0.0;
    Direction m_direction = Idle; // userScrollDirection
    bool m_laidOut = false;
    double m_lastOffset = 0.0; // _lastActualScrollOffset
    double m_effectiveOffset = 0.0; // _effectiveScrollOffset
    double m_lastStretch = 0.0; // _lastStretchOffset
    Geometry m_geometry;

    // The box of the list around the bar
    QPointer<QQuickItem> m_box;
    // The contentY at which the whole margin shows
    double m_start = 0.0;
    bool m_marginWarned = false;

    // How long a finger has rested, by the times of its events and never by the program's clock.
    // Its movements are heard at the window, the lift at the Flickable (eventFilter()). Which of
    // the fingers will be the one that drags the list only the Flickable knows, so all are followed
    struct Finger
    {
        // An id is one of its device: a mouse has 0, and so may a finger
        const QPointingDevice *device = nullptr;
        int id = -1;
        QPointF at;
        FlickableVelocity release;
    };
    QList<Finger> m_fingers;
    QPointer<QQuickWindow> m_window;

    // The way of a snap: by a time and a curve, or by a spring
    bool m_snapping = false;
    double m_elapsed = 0.0;
    double m_snapFrom = 0.0;
    double m_snapTo = 0.0;
    SpringController m_spring { SpringDescription() };
};

} // namespace Material3
