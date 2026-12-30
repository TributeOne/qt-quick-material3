// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): see tabpages.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "tabpages.h"

#include "reveal/flickablescroll_p.h"
#include "reveal/hiddenfocus_p.h"

#include <QtQuick/QQuickWindow>
#include <QtCore/QScopedValueRollback>
#include <QtGui/QEventPoint>
#include <QtGui/QMouseEvent>
#include <QtGui/QPointerEvent>
#include <QtGui/QTouchEvent>

#include <algorithm>
#include <cmath>
#include <utility>

namespace Material3 {

// The plain Flickable's way to a whole page. The source has a spring there, which is the app's
// scroller's; this is Curves.easeOutCubic (flutter: animation/curves.dart) in the tabs' time.
static constexpr Cubic restCurve { 0.215, 0.61, 0.355, 1.0 };
// Below this a finger has stood still (Tolerance.velocity at a device pixel ratio of 1, flutter:
// widgets/scroll_physics.dart, toleranceFor())
static constexpr double stillVelocity = 20.0;
// Part of a pixel, for what adds up to a whole page
static constexpr double nothing = 0.01;
// precisionErrorTolerance (flutter: foundation/constants.dart)
static constexpr double sameNumber = 1e-10;
static constexpr int firstPause = 500;
static constexpr int laterPause = 100;

void TabPage::need()
{
    if (m_needed)
        return;
    m_needed = true;
    emit neededChanged();
}

// The attached object of a page that reads TabPage, else null
static TabPage *attachedTo(QQuickItem *page)
{
    return qobject_cast<TabPage *>(qmlAttachedPropertiesObject<TabPage>(page, false));
}

// What lies on the page the pages leave on the bar's way hears no press of a finger or a mouse:
// this takes them, but on the page they go to (open). The Flickable around still filters them,
// so a finger that holds the pages drags them on.
class LeavingGuard : public QQuickItem
{
public:
    explicit LeavingGuard(QObject *owner)
    {
        setParent(owner);
        setAcceptedMouseButtons(Qt::AllButtons);
        setAcceptTouchEvents(true);
        setVisible(false);
    }

    QRectF open;

    bool contains(const QPointF &point) const override
    {
        return QQuickItem::contains(point) && !open.contains(point);
    }

protected:
    void mousePressEvent(QMouseEvent *event) override { event->accept(); }
    void touchEvent(QTouchEvent *event) override { event->accept(); }
};

TabPages::TabPages(QQuickItem *parent) : QQuickItem(parent)
{
    m_release.setTracker(ReleaseVelocity::ScrollView);
    connect(&m_release, &ReleaseVelocity::pressed, this, &TabPages::fingerCameDown);
    connect(&m_place, &DraggedPlace::moved, this, &TabPages::viewMoved);
    // to see what a finger comes down on, and to end a late one
    setFiltersChildMouseEvents(true);
}

TabPages::~TabPages()
{
    // what is in it goes after it, and tells that
    for (QObject *object : { static_cast<QObject *>(m_strip), static_cast<QObject *>(m_view),
                             static_cast<QObject *>(m_row) }) {
        if (object)
            disconnect(object, nullptr, this, nullptr);
    }
    watchWindow(false);
}

void TabPages::changeInput()
{
    polish();
    emit inputsChanged();
}

void TabPages::setStrip(TabStrip *strip)
{
    if (m_strip == strip)
        return;
    if (m_strip)
        disconnect(m_strip, nullptr, this, nullptr);
    m_strip = strip;
    if (strip) {
        connect(strip, &TabStrip::wayBegan, this, &TabPages::wayBegan);
        connect(strip, &TabStrip::positionMoved, this, &TabPages::barMoved);
    }
    changeInput();
}

void TabPages::setView(QQuickItem *view)
{
    if (m_view == view)
        return;
    if (m_view)
        disconnect(m_view, nullptr, this, nullptr);
    m_scroll.reset();
    m_view = view;
    // of nobody's use where the app tells who moves them
    m_release.setItem(m_told ? nullptr : view);
    // before the signals below: they come with the pages where they are seen
    m_place.follow(view, Qt::Horizontal, &m_release);
    if (view) {
        // by name: Flickable's class is private
        connect(view, SIGNAL(draggingHorizontallyChanged()), this, SLOT(readMovement()));
        connect(view, SIGNAL(movingHorizontallyChanged()), this, SLOT(readMovement()));
    }
    m_late.setView(view, Qt::Horizontal);
    changeInput();
}

void TabPages::setRow(QQuickItem *row)
{
    if (m_row == row)
        return;
    if (m_row)
        disconnect(m_row, nullptr, this, nullptr);
    m_row = row;
    if (row)
        connect(row, &QQuickItem::childrenChanged, this, &QQuickItem::polish);
    changeInput();
}

void TabPages::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    // The way of a finger that drags them is one of both directions then: they rest by what is seen
    if (m_dragging)
        m_restsAsSeen = true;
    // the pages are to lie anew
    m_size = QSizeF();
    changeInput();
}

void TabPages::setMacOS(bool macOS)
{
    if (m_macOS == macOS)
        return;
    m_macOS = macOS;
    changePlatform();
}

void TabPages::setIOS(bool iOS)
{
    if (m_iOS == iOS)
        return;
    m_iOS = iOS;
    changePlatform();
}

void TabPages::changePlatform()
{
    m_release.setScrollPlatform(m_macOS      ? ScrollFling::MacOS
                                        : m_iOS ? ScrollFling::IOS
                                                : ScrollFling::Android);
    emit inputsChanged();
}

// ------------------------------------------------------------------------- the places

int TabPages::index() const
{
    const int index = m_strip ? m_strip->position().index : 0;
    return std::clamp(index, 0, std::max(0, count() - 1));
}

// In a mirrored layout the first page is the rightmost one (Directionality of the PageView)
double TabPages::page() const
{
    if (!m_view || width() <= 0.0)
        return m_page;
    double page = m_view->property("contentX").toReal() / width();
    // a whole one where the division leaves a last bit (getPageFromPixels(), flutter:
    // widgets/page_view.dart:401-410)
    if (std::abs(page - std::round(page)) < sameNumber)
        page = std::round(page);
    return m_mirrored ? count() - 1 - page : page;
}

qreal TabPages::placeOf(double page) const
{
    return (m_mirrored ? count() - 1 - page : page) * width();
}

void TabPages::write(double page)
{
    if (!m_view || width() <= 0.0)
        return;
    const QScopedValueRollback<bool> writing(m_writing, true);
    m_view->setProperty("contentX", placeOf(page));
    m_page = page;
    showSeen();
}

void TabPages::swap(int page, int other)
{
    if (m_swapped == page && m_swappedWith == other)
        return;
    m_swapped = page;
    m_swappedWith = other;
    placePages();
}

void TabPages::placePages()
{
    for (int i = 0; i < count(); ++i) {
        if (!m_pages.at(i))
            continue;
        const int slot = i == m_swapped ? m_swappedWith : i == m_swappedWith ? m_swapped : i;
        m_pages.at(i)->setPosition(QPointF(placeOf(slot), 0.0));
    }
}

// Only what lies in the view is drawn, hears a finger, can have the focus and is told to
// assistive technology. A page that is needed is told so before it is seen.
void TabPages::showSeen()
{
    if (!m_view || width() <= 0.0)
        return;
    const qreal left = m_view->property("contentX").toReal();
    QList<QPointer<QQuickItem>> hidden;
    for (const QPointer<QQuickItem> &page : std::as_const(m_pages)) {
        if (!page)
            continue;
        if (std::abs(page->x() - left) < width() - nothing) {
            if (TabPage *attached = attachedTo(page))
                attached->need();
            if (page)
                page->setVisible(true);
        } else {
            hidden.append(page);
        }
    }
    for (const QPointer<QQuickItem> &page : std::as_const(hidden)) {
        if (!page)
            continue;
        giveUpFocus(page);
        if (page)
            page->setVisible(false);
    }
}

void TabPages::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size())
        polish();
}

void TabPages::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickItem::itemChange(change, value);
    if (change == ItemVisibleHasChanged && value.boolValue)
        polish();
    else if (change == ItemSceneChange && m_watched != value.window)
        watchWindow(false);
}

void TabPages::updatePolish()
{
    if (!m_view || !m_row)
        return;
    QList<QPointer<QQuickItem>> pages;
    const QList<QQuickItem *> children = m_row->childItems();
    for (QQuickItem *child : children) {
        if (!child->inherits("QQuickRepeater"))
            pages.append(child);
    }
    const bool others = pages != m_pages;
    const qsizetype before = m_pages.size();
    if (others) {
        m_pages = pages;
        m_swapped = m_swappedWith = -1;
    }
    const bool resized = m_size != size();
    if (others || resized) {
        m_size = size();
        // The Flickable may move its content for its new size, and tells that
        const QScopedValueRollback<bool> writing(m_writing, true);
        for (const QPointer<QQuickItem> &page : std::as_const(m_pages))
            page->setSize(size());
        placePages();
        m_row->setSize(QSizeF(count() * width(), height()));
        m_view->setProperty("contentWidth", count() * width());
        m_view->setProperty("contentHeight", height());
    }
    if (m_goal >= 0 && resized) {
        // anew from where it was
        scroll()->stop();
        write(m_page);
        settle();
    } else if (m_strip && !m_strip->isSettled()) {
        // It tells its index before the next frame. No page is needed for the one it has until
        // then.
    } else if (!isBusy()) {
        // the bar may have gone on its way: the pages lie in their order again, and hear a finger
        swap(-1, -1);
        watchWindow(false);
        guardLeaving();
        write(index());
        rested();
    } else if (resized && !isOnItsWay()) {
        write(std::clamp(m_page, 0.0, std::max(0.0, count() - 1.0)));
    } else {
        showSeen();
    }
    if (before != m_pages.size())
        emit countChanged();
}

// ------------------------------------------------------------------------- who has them

bool TabPages::isBusy() const
{
    return m_dragging || m_moving || m_held || m_goal >= 0 || isOnItsWay()
            || (m_strip && m_strip->hasNewIndex());
}

void TabPages::readMovement()
{
    if (m_told || !m_view)
        return;
    const bool dragging = m_view->property("draggingHorizontally").toBool();
    const bool moving = m_view->property("movingHorizontally").toBool();
    if (m_dragging && !dragging) {
        // the pages go against the finger to a later one, in a mirrored layout with it
        m_velocity = m_mirrored ? m_release.x() : -m_release.x();
        const FingerWay &finger = m_release.liftedWay();
        if (m_release.wasAlone() && finger.began() && !m_restsAsSeen && width() > 0.0) {
            if (isDragOf(Qt::Horizontal, m_rivals, finger)) {
                m_restsFrom = pageOf(finger);
            } else {
                // the Flickable has taken a finger that is a list's
                m_velocity = 0.0;
                m_restsFrom = m_draggedFrom;
            }
        }
    }
    if (dragging && !m_dragging)
        beginDrag();
    if (moving)
        changeMoving(true);
    changeDragging(dragging);
    changeMoving(moving);
}

// Before the items under it hear of it
void TabPages::fingerCameDown()
{
    if (!m_release.wasAlone())
        return;
    m_caughtAt = isBusy() ? std::optional(page()) : std::nullopt;
}

// The pages go on from where they are seen (gesture/draggedplace.h). The source holds those that
// are on their way from the press on, and here they go on until the Flickable drags: they go back
// to where the finger came down on them. Which page they rest on goes by where they were seen, also
// where the Flickable takes them back to the press.
void TabPages::beginDrag()
{
    const std::optional<double> caughtAt = std::exchange(m_caughtAt, std::nullopt);
    m_caught = caughtAt.has_value();
    m_restsAsSeen = false;
    if (caughtAt && *caughtAt != page())
        write(*caughtAt);
    m_draggedFrom = caughtAt.value_or(std::exchange(m_seenAt, std::nullopt).value_or(page()));
}

void TabPages::tellFromOutside()
{
    m_told = true;
    m_release.setItem(nullptr);
}

void TabPages::setDragging(bool dragging)
{
    tellFromOutside();
    changeDragging(dragging);
}

void TabPages::setMoving(bool moving)
{
    tellFromOutside();
    changeMoving(moving);
}

void TabPages::changeDragging(bool dragging)
{
    if (m_dragging == dragging)
        return;
    m_dragging = dragging;
    if (dragging)
        hold();
    emit draggingChanged();
    if (!dragging)
        settle();
}

void TabPages::changeMoving(bool moving)
{
    if (m_moving == moving)
        return;
    m_moving = moving;
    emit movingChanged();
    if (!moving)
        settle();
}

// A finger has the pages: what moved them lets go, and the bar shows the place they have
void TabPages::hold()
{
    m_goal = -1;
    if (m_scroll)
        m_scroll->stop();
    m_velocity = 0.0;
    m_restsFrom.reset();
    // The pages lie in their order again (:2543-2547)
    swap(-1, -1);
    if (m_strip)
        m_strip->follow(page());
    showSeen();
    guardLeaving();
}

// Where a finger was lifted before the Flickable has moved a thing, what is still to be done is
// what the source's pages have done by then (latedrag.h). Every other event goes on as without
// this.
bool TabPages::childMouseEventFilter(QQuickItem *item, QEvent *event)
{
    // The one that keeps the finger is asked for last, the view itself where nothing in it does
    if (event->type() == QEvent::TouchBegin) {
        m_takenFromTheFinger = false;
        // what is in pages on their way hears no finger in the source
        m_rivals = rivalsOf(m_view, Qt::Horizontal, isBusy() ? m_view.data() : item);
    }
    // Once an app has said who moves them, m_release has the way of an earlier finger for good
    if (!m_told
        && m_late.endsWith(item, event, m_rivals, m_release.liftedWay(), m_release.wasAlone())) {
        if (m_strip && !m_takenFromTheFinger)
            takeLateDrag();
        // What the finger came down on is not tapped: the grab goes from it to the pages. The
        // Flickable itself has the end of the press to do.
        if (item != m_view) {
            event->accept();
            return true;
        }
    }
    return QQuickItem::childMouseEventFilter(item, event);
}

// Where the source's pages are after that way of a finger
double TabPages::pageOf(const FingerWay &finger) const
{
    // A list or other pages around them hear the finger too, and then the drag waits for its 18 px
    const bool fromThePress = m_caught && !m_rivals.aroundAcross && !m_rivals.aroundAlong;
    const double way = (fromThePress ? finger.sincePress() : finger.sinceBegan()).x();
    return m_draggedFrom + (m_mirrored ? way : -way) / width();
}

void TabPages::takeLateDrag()
{
    beginDrag();
    changeDragging(true);
    // an app may have taken them over in a handler, or the bar away
    if (m_told)
        return;
    if (m_strip) {
        const double sign = m_mirrored ? 1.0 : -1.0;
        write(std::clamp(pageOf(m_release.liftedWay()), 0.0, std::max(0.0, count() - 1.0)));
        // a page that comes into view with that may have been the end of the bar
        if (m_strip)
            m_strip->follow(page());
        m_velocity = sign * m_release.x();
    }
    // to a page, or once letGo() is there where the finger had stopped them on their way
    changeDragging(false);
}

void TabPages::letGo()
{
    m_held = false;
    if (!isOnItsWay())
        watchWindow(false);
    guardLeaving();
    settle();
}

// Over the pages while the bar moves them or a finger holds them: open on the page they go to
// while they are on their way
void TabPages::guardLeaving()
{
    const bool needed = (isOnItsWay() || m_held) && m_row && m_row->parentItem() && width() > 0.0;
    if (!needed) {
        if (m_guard)
            m_guard->setVisible(false);
        return;
    }
    if (!m_guard)
        m_guard = new LeavingGuard(this);
    m_guard->setParentItem(m_row->parentItem());
    m_guard->setZ(m_row->z() + 1);
    m_guard->setPosition(m_row->position());
    m_guard->setSize(QSizeF(count() * width(), height()));
    static_cast<LeavingGuard *>(m_guard.data())->open = isOnItsWay()
            ? QRectF(placeOf(index()), 0.0, width(), height())
            : QRectF();
    m_guard->setVisible(true);
}

// Whether a place in the window lies on the page the bar takes the pages to
bool TabPages::onPageTheyGoTo(QPointF scenePos) const
{
    if (!isOnItsWay() || !m_row || width() <= 0.0)
        return false;
    const qreal x = m_row->mapFromScene(scenePos).x() - placeOf(index());
    return x >= 0.0 && x < width();
}

// Nobody moves the pages any more: to a whole page, and then they rest there
void TabPages::settle()
{
    if (m_dragging || m_moving || m_held || isOnItsWay() || !m_strip || m_strip->hasNewIndex()
        || count() == 0 || width() <= 0.0)
        return;
    const double at = page();
    const int goal = pageToRestOn(std::exchange(m_restsFrom, std::nullopt).value_or(at),
                                  std::exchange(m_velocity, 0.0), count());
    if (std::abs(at - goal) * width() > nothing) {
        m_goal = goal;
        if (scroll()->scrollTo(placeOf(goal), true))
            return;
    }
    m_goal = -1;
    watchWindow(false);
    m_strip->rest(goal);
    if (at != goal)
        write(goal);
    rested();
}

int TabPages::pageToRestOn(double page, double velocity, int count)
{
    if (velocity < -stillVelocity)
        page -= 0.5;
    else if (velocity > stillVelocity)
        page += 0.5;
    return std::clamp(int(std::lround(page)), 0, std::max(0, count - 1));
}

FlickableScroll *TabPages::scroll()
{
    if (!m_scroll) {
        m_scroll = std::make_unique<FlickableScroll>(m_view, Qt::Horizontal,
                                                     int(TabMotion::duration), restCurve);
    }
    return m_scroll.get();
}

void TabPages::viewMoved()
{
    if (m_writing || width() <= 0.0)
        return;
    if (!m_dragging && m_view->property("draggingHorizontally").toBool())
        m_seenAt = m_page;
    m_page = page();
    showSeen();
    if (!m_strip)
        return;
    if (m_dragging) {
        m_strip->follow(m_page);
        return;
    }
    // A step of a scroller that has not let go yet
    if (isOnItsWay() || m_strip->hasNewIndex())
        return;
    if (m_moving || m_goal >= 0) {
        m_strip->follow(m_page);
        if (m_goal >= 0 && std::abs(m_page - m_goal) * width() <= nothing)
            settle();
        return;
    }
    // The first step of a Flickable's drag where it goes back to the press (draggedplace.h), which
    // it tells after it, or somebody else, who has no say in it: the next polish knows
    polish();
}

// The bar goes to a new index (_warpToCurrentIndex(), :2487-2549)
void TabPages::wayBegan()
{
    // the finger has them: its next move takes the bar back
    if (m_dragging)
        return;
    // Another tab ends a drag of the source (widgets/scroll_position.dart, beginActivity();
    // widgets/scrollable.dart, _disposeDrag()), and one that has begun with the press ends with it.
    // A deviation: so does every finger here, as the page under it is hidden and nobody hears of
    // its lift. The Flickable's own drag takes them back.
    m_takenFromTheFinger = true;
    m_goal = -1;
    m_caughtAt.reset();
    m_restsFrom.reset();
    if (m_scroll)
        m_scroll->stop();
    const double at = page();
    m_held = false;
    if (m_moving)
        emit pagesTaken();
    swap(-1, -1);
    // an app may have taken the bar away in a handler of either
    if (!m_strip)
        return;
    const TabPosition &position = m_strip->position();
    const int goal = std::clamp(position.index, 0, std::max(0, count() - 1));
    const int before = std::clamp(position.previousIndex, 0, std::max(0, count() - 1));
    m_from = at;
    // Not past all the pages between: the one that is shown changes places with the one beside the
    // goal (_warpToNonAdjacentTab())
    if (std::abs(goal - before) > 1 && at != goal) {
        const int beside = goal > before ? goal - 1 : goal + 1;
        swap(before, beside);
        m_from = beside;
    }
    write(m_from);
    // before its first step and not with it
    if (QQuickItem *page = m_pages.value(goal)) {
        if (TabPage *attached = attachedTo(page))
            attached->need();
    }
    watchWindow(true);
    guardLeaving();
}

void TabPages::barMoved()
{
    if (m_dragging || m_held) {
        // tabs have joined or left meanwhile
        if (!isOnItsWay())
            m_strip->follow(page());
        return;
    }
    if (isOnItsWay()) {
        write(m_from + (index() - m_from) * m_strip->way());
        return;
    }
    watchWindow(false);
    guardLeaving();
    swap(-1, -1);
    // arrived, or at an index at once since the tabs are others, and the pages may be soon
    if (!m_moving && m_goal < 0) {
        // what a finger left for pages that were others then
        m_velocity = 0.0;
        m_restsFrom.reset();
        write(index());
    }
    polish();
}

// ------------------------------------------------------------------------- a finger on the way

// While the bar moves the pages a finger that comes down on them holds them, as it holds the
// source's PageView. No item in them can tell that before it, so the window is listened to.
void TabPages::watchWindow(bool watch)
{
    QQuickWindow *window = watch ? this->window() : nullptr;
    if (m_watched == window)
        return;
    if (m_watched)
        m_watched->removeEventFilter(this);
    m_watched = window;
    if (window)
        window->installEventFilter(this);
}

bool TabPages::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::TouchBegin: {
        const QEventPoint &point = static_cast<QPointerEvent *>(event)->points().first();
        // its place in the window; scenePosition() is that on the screen still, before the window
        // has handled it (Qt 6.11.3: qguiapplication.cpp, processTouchEvent())
        // but on the page they go to, which a finger has as resting pages (guardLeaving())
        if (isOnItsWay() && contains(mapFromScene(point.position()))
            && !onPageTheyGoTo(point.position())) {
            m_held = true;
            hold();
        }
        break;
    }
    case QEvent::TouchEnd:
    case QEvent::TouchCancel:
        // after those have heard of it who may drag the pages
        if (m_held)
            QMetaObject::invokeMethod(this, &TabPages::letGo, Qt::QueuedConnection);
        break;
    default:
        break;
    }
    return QQuickItem::eventFilter(watched, event);
}

// ------------------------------------------------------------------------- ahead

void TabPages::rested()
{
    m_caughtAt.reset();
    if (!m_ahead.isActive() && isVisible())
        m_ahead.start(m_hasRested ? laterPause : firstPause, this);
}

void TabPages::timerEvent(QTimerEvent *event)
{
    if (event->timerId() != m_ahead.timerId()) {
        QQuickItem::timerEvent(event);
        return;
    }
    m_ahead.stop();
    // the next rest comes back here
    if (isBusy() || !isVisible())
        return;
    m_hasRested = true;
    prepareNext();
}

void TabPages::prepareNext()
{
    for (const int beside : { index() + 1, index() - 1 }) {
        QQuickItem *page = m_pages.value(beside);
        TabPage *attached = page ? attachedTo(page) : nullptr;
        if (!attached || attached->isNeeded())
            continue;
        attached->need();
        rested();
        return;
    }
}

} // namespace Material3
