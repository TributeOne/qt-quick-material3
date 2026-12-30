// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): how its TabBarView (tabs.dart,
// _TabBarViewState) ties its pages to the TabController, and the page on which the
// framework's PageScrollPhysics comes to rest (Flutter 3.47.9,
// https://github.com/flutter/flutter, widgets/page_view.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// A file name without another word is tabs.dart of material_ui, as in "(:2556)".

#pragma once

#include "tabstrip.h"
#include "gesture/draggedplace.h"
#include "gesture/latedrag.h"
#include "gesture/pointervelocity.h"

#include <QtQml/qqml.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QBasicTimer>
#include <QtCore/QList>
#include <QtCore/QPointer>

#include <memory>
#include <optional>

namespace Material3 {

class FlickableScroll;

// TabPage.needed on a page of a TabBarView: whether the page has been seen, or may be soon. A page
// that is costly to make is made then:
//
//     Loader {
//         active: TabPage.needed
//         asynchronous: true
//         sourceComponent: AlbumList { }
//     }
//
// It turns true for the page that is shown at once, also where a finger or a tap brings it into
// view, and for those beside it while nothing moves: one after the other, 100 ms after the pages
// have come to rest, and 500 ms after the view is first shown, since the page the view is on may
// still come in itself. With asynchronous a Loader then makes the page between the frames.
//
// It stays true: a page that has been made keeps its place in its list. The source builds a page
// each time it comes into view, and throws it away after that.
class TabPage : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool needed READ isNeeded NOTIFY neededChanged FINAL)
    QML_ELEMENT
    QML_UNCREATABLE("TabPage is an attached type")
    QML_ATTACHED(Material3::TabPage)

public:
    using QObject::QObject;

    static TabPage *qmlAttachedProperties(QObject *object) { return new TabPage(object); }

    bool isNeeded() const { return m_needed; }
    void need();

signals:
    void neededChanged();

private:
    bool m_needed = false;
};

// What TabBarView.qml is built on: the places of the pages in a Flickable, which of them are
// seen, and the tie to the bar, which has the index and the one clock (TabStrip).
//
// Who has the pages:
// - The bar, on its way to a new index: every step of it writes contentX.
// - A finger: dragging. The bar follows the pages, and a way of it ends.
// - What brings them to rest on a whole page after that: moving. The app's scroller, or, where the
//   pages are in a plain Flickable, this one.
// Unless one of the two is set they are read from the Flickable.
//
// On the bar's way the page the pages go to hears a finger and a mouse at once, as resting pages
// do, and the pages go on; a finger on the page they leave holds them, and what is there hears
// nothing of it, nor of a mouse (guardLeaving()). The source's pages ignore every pointer on
// that way (flutter: widgets/scroll_activity.dart, DrivenScrollActivity.shouldIgnorePointer),
// and a finger holds them; a deliberate deviation, as qt-native-extras' PageScroller has it.
class TabPages : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(Material3::TabStrip *strip READ strip WRITE setStrip NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QQuickItem *view READ view WRITE setView NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QQuickItem *row READ row WRITE setRow NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY inputsChanged FINAL)
    // Whose velocity of a finger turns a page (gesture/scrollfling.h): macOS's, iOS's, or that of
    // the others
    Q_PROPERTY(bool macOS READ isMacOS WRITE setMacOS NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool iOS READ isIOS WRITE setIOS NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool dragging READ isDragging WRITE setDragging NOTIFY draggingChanged FINAL)
    Q_PROPERTY(bool moving READ isMoving WRITE setMoving NOTIFY movingChanged FINAL)
    Q_PROPERTY(int count READ count NOTIFY countChanged FINAL)
    QML_ELEMENT

public:
    explicit TabPages(QQuickItem *parent = nullptr);
    ~TabPages() override;

    TabStrip *strip() const { return m_strip; }
    void setStrip(TabStrip *strip);
    // The Flickable, and the item in it that has the pages as its children
    QQuickItem *view() const { return m_view; }
    void setView(QQuickItem *view);
    QQuickItem *row() const { return m_row; }
    void setRow(QQuickItem *row);
    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);
    bool isMacOS() const { return m_macOS; }
    void setMacOS(bool macOS);
    bool isIOS() const { return m_iOS; }
    void setIOS(bool iOS);
    bool isDragging() const { return m_dragging; }
    void setDragging(bool dragging);
    bool isMoving() const { return m_moving; }
    void setMoving(bool moving);
    int count() const { return int(m_pages.size()); }

    // The page to rest on, from a place between two and the velocity in pages' direction there
    // (PageScrollPhysics, flutter: widgets/page_view.dart:591-622)
    static int pageToRestOn(double page, double velocity, int count);

signals:
    void inputsChanged();
    void draggingChanged();
    void movingChanged();
    void countChanged();
    // The bar moves the pages from here on: a scroller that still moves them lets go
    void pagesTaken();

protected:
    void updatePolish() override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    void timerEvent(QTimerEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    bool childMouseEventFilter(QQuickItem *item, QEvent *event) override;

private slots:
    void readMovement();
    void viewMoved();
    void fingerCameDown();

private:
    void changeInput();
    void changePlatform();
    void tellFromOutside();
    void changeDragging(bool dragging);
    void changeMoving(bool moving);
    void beginDrag();
    void wayBegan();
    void barMoved();
    bool isOnItsWay() const { return m_strip && m_strip->isAnimating(); }
    bool isBusy() const;
    void hold();
    void letGo();
    double pageOf(const FingerWay &finger) const;
    void guardLeaving();
    void takeLateDrag();
    bool onPageTheyGoTo(QPointF scenePos) const;
    void settle();
    void rested();
    void watchWindow(bool watch);

    int index() const;
    double page() const;
    qreal placeOf(double page) const;
    void write(double page);
    void swap(int page, int other);
    void placePages();
    void showSeen();
    void prepareNext();
    FlickableScroll *scroll();

    QPointer<TabStrip> m_strip;
    QPointer<QQuickItem> m_view;
    QPointer<QQuickItem> m_row;
    bool m_mirrored = false;
    bool m_macOS = false;
    bool m_iOS = false;
    // Whether the two come from the app
    bool m_told = false;
    bool m_dragging = false;
    bool m_moving = false;

    QList<QPointer<QQuickItem>> m_pages;
    // Two pages that have changed places for the way to a tab that is not beside
    int m_swapped = -1;
    int m_swappedWith = -1;
    // The place last seen, for another size
    double m_page = 0.0;
    QSizeF m_size;
    // The page the way of the bar began at
    double m_from = 0.0;
    bool m_writing = false;

    // Coming to rest in a plain Flickable: made when first needed, the page it goes to, or -1
    std::unique_ptr<FlickableScroll> m_scroll;
    int m_goal = -1;
    // At the end of the drag, in points a second
    double m_velocity = 0.0;
    ReleaseVelocity m_release;
    DraggedPlace m_place;
    LateDrag m_late;
    // Who else hears the finger
    FingerRivals m_rivals;
    // Where the pages were as a finger came down on them on their way, until they have come to rest
    // or go another way
    std::optional<double> m_caughtAt;
    // Where they were seen before a drag that goes back to the press all the same
    // (gesture/draggedplace.h)
    std::optional<double> m_seenAt;
    // Where they were seen as the drag began
    double m_draggedFrom = 0.0;
    // The drag has caught them on their way
    bool m_caught = false;
    // They lie in the other direction since the drag began: they rest by what is seen
    bool m_restsAsSeen = false;
    // The bar has gone to another tab since a finger came down
    bool m_takenFromTheFinger = false;
    // Where the source has the pages at the lift. The Flickable is behind it by the moves it takes
    // to begin, and this alone says on which page they rest.
    std::optional<double> m_restsFrom;

    // A finger that has come down on pages that were on their way
    bool m_held = false;
    // Over the pages but the one they go to, while they are on their way or held: made when first
    // needed, next to the row
    QPointer<QQuickItem> m_guard;
    QPointer<QQuickWindow> m_watched;

    // The pages beside are made ready
    QBasicTimer m_ahead;
    bool m_hasRested = false;
};

} // namespace Material3
