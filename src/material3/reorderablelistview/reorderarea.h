// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the drag of a
// row in its SliverReorderableList (widgets/reorderable_list.dart) with the recognizers that
// begin it (gestures/multidrag.dart) and the scrolling at the edges
// (widgets/scrollable_helpers.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: RL is flutter: widgets/reorderable_list.dart, MD is flutter:
// gestures/multidrag.dart, SH is flutter: widgets/scrollable_helpers.dart.

#pragma once

#include "reordermath.h"
#include "reordermotion.h"
#include "gesture/dragfilter.h"
#include "motion/animationcontroller.h"
#include "motion/motionclock.h"

#include <QtQuick/QQuickItem>
#include <QtGui/QPointingDevice>
#include <QtQml/QQmlComponent>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QHash>
#include <QtCore/QPointer>
#include <QtCore/QSet>

#include <memory>
#include <utility>

namespace Material3 {

class ReorderableDragStartListener;

// What makes a ListView a ReorderableListView, and nothing an app uses. It lies over the view of
// the list, which is its parent, takes no press for itself, and acts on the rows that exist, in
// place: it wraps none of them, so the delegates, the model and the scrolling stay those of the
// ListView. It never writes the model, and contentX or contentY only while it scrolls at an edge
// and once after the app was told of a move, so that the rows are where the drop left them
// (complete(), requestMove()).
//
// A press. The whole row begins the drag after a long press (longPress), or a listener or a
// handle does (press()). Until then the press is everybody's: the area only watches the window's
// events and gives up when the pointer goes too far, when the list scrolls or when somebody
// else, a Flickable around the list, takes it. Then it takes the grab, as the source's
// recognizer wins the arena, and what was pressed in the row is not clicked.
//
// The events are read with a filter of the application, as PressOutside does
// (textfield/pressoutside.h). One on the window hears nothing of a finger while a popup is shown,
// and the dragged row lies in one: the overlay of the popups filters the window too, delivers the
// touch itself and keeps the event (Qt 6.11.3: qquickoverlay.cpp, eventFilter()). A filter of the
// application comes before those of an object. It looks at the events of the area's own window, and
// there at the one point of the press, and at the release of the button of the drag over another
// window; it takes none, and is there from the press until the release or whatever ends the press
// or the drag before (watch(), unwatch()). In a QQuickWidget its own window is one that nobody
// sees, and the events come to the window of the widget before: that is no other one.
//
// The drag. The row goes, as it is, into a popup of the window, the source's overlay
// (RL:914-917), inside the item that is drawn behind it; there it keeps its place in the
// coordinates of the list, in an item that stands for the list's contentItem, so nothing that is
// bound to its parent changes. ListView.delayRemove keeps it when it is scrolled away, and with it
// all rows between it and the view. The list does not draw a row whose place is out of its view,
// wherever the row is, so a picture of the row stands for it then (syncPicture()). The other rows
// are shifted (ReorderShift), those near the view only. Let go, the row goes to its new place, in
// 250 ms or, where it was held for less, in as long as that, since the source's animation goes back
// from where it is (RL:1560, 1578). Only then is everything put back and moved() told, in this
// order, both before the next picture. reordering is false after that only, as the source ends
// the drag after its callback (RL:978-987): what an app holds back until then does not come between
// the drop and the indexes it is told.
//
// What a frame costs. While the list scrolls beneath a held row, it is asked for its rows once for
// a step, whether the gap moves or not (findGap()), once since it was scrolled, and once more
// where it made or placed rows in its own layout (updatePolish()): twice for most pictures and
// three times at most, each time for the rows of three views. Neither the length of the list nor
// the way it was scrolled makes that more: it is the same with 300 and 3000 rows, and after 1000
// and 100000 pixels. What grows with the way is the number of rows the list keeps, which it goes
// over in each layout of its own (6.11.3: qquicklistview.cpp, layoutVisibleItems()). With rows of
// 50, measured offscreen on a Mac, a frame with a held row takes about 0.5 ms after 1000 pixels,
// 1.3 after 20000 and 10 after 100000, against 0.4 without a drag; it was not measured on a phone.
// The source goes over its rows once for a step and once more when the gap moves (RL:1052, 1112);
// its rows are laid out before that, while a ListView places them after the scrolling, and the
// handles follow.
//
// What ends it without a word: a grab that is taken away, a list that is hidden or whose model
// changed in number or under the row, a window that is hidden, another press on a row
// (RL:838-845), cancel(). Not a window or an application that is no longer the active one
// (keepsGrab()).
class ReorderArea : public QQuickItem, private MotionClock::Client
{
    Q_OBJECT
    Q_PROPERTY(bool horizontal READ isHorizontal WRITE setHorizontal NOTIFY horizontalChanged FINAL)
    // The first row is at the bottom, or on the right
    Q_PROPERTY(bool reversed READ isReversed WRITE setReversed NOTIFY reversedChanged FINAL)
    // The layout is right to left: where a handle lies in a vertical list
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY mirroredChanged FINAL)
    // A long press anywhere on a row drags it
    Q_PROPERTY(bool longPress READ hasLongPress WRITE setLongPress NOTIFY longPressChanged FINAL)
    // The handle on every row, or null for none
    Q_PROPERTY(QQmlComponent *handle READ handle WRITE setHandle NOTIFY handleChanged FINAL)
    // The popup the dragged row is in, and the item behind it
    Q_PROPERTY(QQmlComponent *overlay MEMBER m_overlayComponent NOTIFY componentsChanged FINAL)
    // What draws the dragged row while the list does not
    Q_PROPERTY(QQmlComponent *picture MEMBER m_pictureComponent NOTIFY componentsChanged FINAL)
    Q_PROPERTY(QQmlComponent *decorator MEMBER m_decoratorComponent NOTIFY componentsChanged FINAL)
    Q_PROPERTY(QQuickItem *boundary MEMBER m_boundary NOTIFY componentsChanged FINAL)
    Q_PROPERTY(qreal velocityScalar MEMBER m_velocityScalar NOTIFY componentsChanged FINAL)

    // From the start until the row is in its place again
    Q_PROPERTY(bool reordering READ isReordering NOTIFY reorderingChanged FINAL)
    // While the pointer has the row
    Q_PROPERTY(bool held READ isHeld NOTIFY heldChanged FINAL)
    Q_PROPERTY(QQuickItem *proxyItem READ proxyItem NOTIFY proxyItemChanged FINAL)
    Q_PROPERTY(Material3::ReorderProxyMotion *motion READ motion CONSTANT FINAL)
    QML_ELEMENT

public:
    static constexpr double longPressTimeout = 500.0; // flutter: gestures/constants.dart:29
    static constexpr double touchSlop = 18.0; // flutter: gestures/constants.dart:65
    static constexpr double mouseSlop = 1.0; // flutter: gestures/constants.dart:103
    static constexpr double proxyDuration = 250.0; // RL:1560
    static constexpr double handleMargin = 8.0; // reorderable_list.dart:447, 464

    explicit ReorderArea(QQuickItem *parent = nullptr);
    ~ReorderArea() override;

    bool isHorizontal() const { return m_horizontal; }
    void setHorizontal(bool horizontal);
    bool isReversed() const { return m_reversed; }
    void setReversed(bool reversed);
    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);
    bool hasLongPress() const { return m_longPress; }
    void setLongPress(bool longPress);
    QQmlComponent *handle() const { return m_handleComponent; }
    void setHandle(QQmlComponent *handle);

    bool isReordering() const { return m_reordering || m_tells; }
    bool isHeld() const { return m_held; }
    // Whether the events of the application come by here, for tests
    bool isWatching() const { return m_watching; }
    // Whether the clock is needed, for the press or for something that moves, for tests
    bool isMoving() const { return isRunning(); }
    QQuickItem *proxyItem() const { return m_reordering ? m_proxy.data() : nullptr; }
    ReorderProxyMotion *motion() { return &m_motion; }

    // The area of the list the item is in a row of, and that row
    static ReorderArea *around(const QQuickItem *item, QQuickItem **row);

    // A press on the row that may drag it: after a long press, or once it went far enough. The
    // holder is the listener that has the press for itself, so that the drag of a mouse begins at
    // once, as that of the only recognizer in the source's arena, and the listener keeps the
    // grab; null where an item in the row may want it too.
    void press(const QPointerEvent *event, const QEventPoint &point, QQuickItem *row,
               bool delayed, ReorderableDragStartListener *holder);
    // Whether the item, which has the pointer for the area, has it still although Qt took the grab
    bool keepsGrab(QQuickItem *item);
    // The listener lost the grab it had
    void grabLost(const ReorderableDragStartListener *holder);

    // Everything back where it was, and no signal (cancelReorder(), RL:869)
    Q_INVOKABLE void cancel();
    // Tells moved(), if the row would come to another place (_handleReorderItem(), RL:1016-1030)
    Q_INVOKABLE void requestMove(int index, int insertIndex);
    Q_INVOKABLE QQuickItem *handleAt(int index) const;

    // For measuring and tests, a drag without a pointer: picks the row up, if it is not, and
    // holds it that far from its place; and lets it go
    Q_INVOKABLE bool dragBy(int index, const QPointF &way);
    Q_INVOKABLE void letGo();

signals:
    void horizontalChanged();
    void reversedChanged();
    void mirroredChanged();
    void longPressChanged();
    void handleChanged();
    void componentsChanged();
    void reorderingChanged();
    void proxyItemChanged();
    void heldChanged();
    void started(int index);
    void ended(int index);
    void moved(int oldIndex, int newIndex);

protected:
    void componentComplete() override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    void updatePolish() override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseUngrabEvent() override;
    void touchEvent(QTouchEvent *event) override;
    void touchUngrabEvent() override;

private slots:
    void listMoved();
    void listCounted();
    void listMadeAnew() { m_isMadeAnew = true; }
    void rowTakenOut() { m_isTakenOut = true; }
    void rowGone(QObject *row);

private:
    // The pointer that may begin a drag, or has the row
    struct Press
    {
        bool active = false;
        bool touch = false;
        bool delayed = false;
        int id = -1;
        quint64 timestamp = 0;
        QPointer<const QPointingDevice> device;
        QPointer<QQuickItem> row;
        QPointer<ReorderableDragStartListener> holder;
        // in the scene
        QPointF from;
        QPointF at;
        // from, where that was in the list when the row was picked up
        QPointF picked;
    };
    // What the area has made for a row that exists
    struct RowParts
    {
        QPointer<ReorderShift> shift;
        QPointer<QQuickItem> handle;
        int index = -1;
    };

    void advance(double milliseconds) override;
    bool isRunning() const override;

    QQuickItem *list() const { return parentItem(); }
    QQuickItem *content() const;
    int count() const;
    QQuickItem *rowAt(int index) const;
    int indexOf(QQuickItem *row) const;
    // The rows in the view and a view beyond each of its ends, one after the other
    struct NearRows
    {
        QList<QQuickItem *> rows;
        // the index of the first one
        int first = -1;
        // Those without a size across the list, which a ListView does not find as long as it finds
        // no other (6.11.3: qquicklistview.cpp:320-323)
        QList<QQuickItem *> withoutSize;
    };
    NearRows rows() const;
    // A row in sight that is not the one that moves, with the index and the place in the view it is
    // to have afterwards; one that is only near where none is in sight, and without a row where
    // there is neither
    struct KeptRow
    {
        QPointer<QQuickItem> row;
        int index = -1;
        double place = 0.0;
        bool isInSight = false;
    };
    KeptRow keptRow(int index, int insertIndex) const;
    // The header or the footer in sight, with the place it has, and no index
    KeptRow keptEnd() const;
    // The row at the place, in the coordinates of the area, or null where something covers it
    QQuickItem *pressedRow(const QPointF &place) const;
    // How far the list can be scrolled
    std::pair<double, double> bounds() const;
    bool isAtTheBeginning() const;
    // Tells of what has changed since it was told last: an alias of the list passes each signal on
    // to the app, also one without a change
    void tellOfTheDrag();
    double along(const QPointF &point) const { return m_horizontal ? point.x() : point.y(); }
    QPointF onAxis(double value) const
    {
        return m_horizontal ? QPointF(value, 0.0) : QPointF(0.0, value);
    }
    double startOf(const QQuickItem *row) const { return along(row->position()); }
    double extentOf(const QQuickItem *row) const
    {
        return m_horizontal ? row->width() : row->height();
    }
    double position() const;

    ReorderMath::Drag heldRow() const;
    QList<ReorderMath::Row> targets(const NearRows &existing) const;
    double gapExtent() const;

    void watch(const QPointingDevice *device);
    void unwatch();
    void losePress();
    void grabbed(QObject *grabber, QPointingDevice::GrabTransition transition,
                 const QPointerEvent *event, const QEventPoint &point);
    void pointerMoved(const QPointF &place);
    void pointerReleased(const QPointF &place);
    bool startByPress();
    std::unique_ptr<QPointerEvent> pointerNow() const;
    void follow();
    void listShifted();
    bool takeGrab();
    void takeFromRow();
    void giveGrabBack();
    void leaveTheList();

    bool lift(QQuickItem *row, int index);
    bool makeOverlay(QQuickItem *row, int index);
    // The row is held at m_way from its place
    void hold();
    // Whether the gap is elsewhere now
    void findGap();
    void release();
    void complete();
    void putBack();
    void showHandles();
    bool isDragValid() const;
    void place();
    void syncPicture();
    // Scrolls so that the row is at that place in the view, as far as the list goes
    void scrollTo(const QQuickItem *row, double place);
    void scrollIfNeeded();
    void runClock() { MotionClock::run(this); }
    void syncRows(bool animate) { syncRows(rows(), animate); }
    void syncRows(const NearRows &existing, bool animate);
    RowParts &partsOf(QQuickItem *row);
    void placeHandle(QQuickItem *row, RowParts &parts, const QRectF &view);
    void keepRow(bool keep);

    bool m_horizontal = false;
    bool m_reversed = false;
    bool m_mirrored = false;
    bool m_longPress = false;
    bool m_complete = false;
    QPointer<QQmlComponent> m_handleComponent;
    QPointer<QQmlComponent> m_overlayComponent;
    QPointer<QQmlComponent> m_decoratorComponent;
    QPointer<QQmlComponent> m_pictureComponent;
    QPointer<QQuickItem> m_boundary;
    qreal m_velocityScalar = 50.0;

    Press m_press;
    PressTimer m_timer;
    QPointer<QQuickWindow> m_watched;
    bool m_watching = false;
    QMetaObject::Connection m_grabs;
    QMetaObject::Connection m_shown;
    QMetaObject::Connection m_pictures;

    bool m_reordering = false;
    bool m_held = false;
    // The pointer of m_press has the row, and not dragBy()
    bool m_followed = false;
    // The grab is the area's own
    bool m_grabbing = false;
    QPointer<QQuickItem> m_row;
    int m_index = -1;
    int m_insertIndex = -1;
    int m_count = 0;
    // The way of the pointer since the press, in the coordinates of the list
    QPointF m_way;
    // The row's place in the view when it was picked up, and where it is held
    QPointF m_start;
    QPointF m_place;
    // Where it goes when it is let go, in the content's coordinates, or in those of the view where
    // the gap is gone (m_isGapGone)
    double m_dropStart = 0.0;
    AnimationController m_proxyWay { proxyDuration };
    ReorderProxyMotion m_motion;

    bool m_scrolling = false;
    double m_scrollFrom = 0.0;
    double m_scrollTo = 0.0;
    double m_scrollTime = 0.0;

    QPointer<QObject> m_popup;
    QPointer<QQuickItem> m_proxy;
    QPointer<QQuickItem> m_slot;
    QPointer<QQuickItem> m_picture;
    QPointer<QQuickItem> m_next;
    bool m_delayedRemove = false;

    QHash<QObject *, RowParts> m_parts;
    // Those of m_parts that were near the view when that was looked at last
    QSet<QObject *> m_near;
    // While a handle is made, which is a new child of the list's content and no row
    bool m_makesHandle = false;
    // All rows have been made anew since the app was told of a move (requestMove())
    bool m_isMadeAnew = false;
    // The app took the dropped row out of its model instead of moving it (complete())
    bool m_isTakenOut = false;
    // The app scrolled the list when it was told, and keeps that place
    bool m_isScrolledByApp = false;
    // From when the dropped row is put back until the app was told of the move
    bool m_tells = false;
    // What the app was told last, the proxy to compare it only
    bool m_isReorderingTold = false;
    QQuickItem *m_toldProxy = nullptr;
    // The row was let go while there was none on either side of the gap
    bool m_isGapGone = false;
};

// What the dragged row lies in: it stands for the contentItem of the list, as large as that and
// with the row at the place it has there, so that the row may go on being bound to its parent
class ReorderSlot : public QQuickItem
{
    Q_OBJECT

public:
    explicit ReorderSlot(ReorderArea *area);
    ReorderArea *area() const { return m_area; }

protected:
    // It has the finger while another one scrolls the list (ReorderArea::leaveTheList())
    void mouseUngrabEvent() override;
    void touchUngrabEvent() override;

private:
    QPointer<ReorderArea> m_area;
};

} // namespace Material3
