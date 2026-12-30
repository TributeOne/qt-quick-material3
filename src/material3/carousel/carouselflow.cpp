// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): see carouselflow.h. The springs with which it comes to rest
// on an item are those of the framework's ScrollPhysics (Flutter 3.47.9,
// https://github.com/flutter/flutter, widgets/scroll_physics.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "carouselflow.h"
#include "carouselitemmask.h"

#include "ink/inkonneed.h"
#include "ink/moduleitem_p.h"
#include "reveal/flickablescroll_p.h"
#include "reveal/hiddenfocus_p.h"

#include <QtQml/qqmlinfo.h>
#include <QtQuick/QQuickWindow>
#include <QtCore/QScopedValueRollback>

#include <algorithm>
#include <cmath>
#include <utility>

namespace Material3 {

// The spring is that of the platform's ScrollPhysics (flutter:
// widgets/scroll_configuration.dart:243-256), which CarouselScrollPhysics takes over (:1574):
// BouncingScrollPhysics with ScrollDecelerationRate.fast on macOS has its own. Which velocities
// of a finger count there is in gesture/scrollfling.h.
static SpringDescription restSpring(bool macOS)
{
    if (macOS) // widgets/scroll_physics.dart:815-816
        return SpringDescription::withDampingRatio(0.3, 75.0, 1.3);
    // widgets/scroll_physics.dart:411-415
    return SpringDescription::withDampingRatio(0.5, 100.0, 1.1);
}

static constexpr Cubic easeCurve { 0.25, 0.1, 0.25, 1.0 }; // flutter: animation/curves.dart
// Part of a pixel, for what adds up to a whole item
static constexpr double nothing = 0.01;
// How far an infinite carousel can be scrolled to either side before it has to come to rest. The
// source adds a cycle at its start whenever there is less than one (:1876-1890).
static constexpr double room = 1e6;

CarouselFlow::CarouselFlow(QQuickItem *parent) : QQuickItem(parent)
{
    connect(this, &CarouselFlow::inputsChanged, this, &QQuickItem::polish);
    m_release.setTracker(ReleaseVelocity::ScrollView);
    connect(&m_release, &ReleaseVelocity::pressed, this, &CarouselFlow::fingerCameDown);
    connect(&m_release, &ReleaseVelocity::pannedChanged, this, &CarouselFlow::pannedChanged);
    connect(&m_place, &DraggedPlace::moved, this, &CarouselFlow::viewMoved);
    // to see what a finger comes down on, and to end a late one
    setFiltersChildMouseEvents(true);
    connect(this, &CarouselFlow::inputsChanged, this, [this] {
        m_release.setScrollPlatform(m_macOS      ? ScrollFling::MacOS
                                    : m_iOS ? ScrollFling::IOS
                                            : ScrollFling::Android);
        m_late.setView(m_view, m_orientation);
    });
    connect(this, &CarouselFlow::itemClipChanged, this, &QQuickItem::polish);
    connect(this, &CarouselFlow::radiusChanged, this, &QQuickItem::polish);
}

CarouselFlow::~CarouselFlow()
{
    // what is in it goes after it, and tells that
    for (QQuickItem *item : { m_view.data(), m_contents.data() }) {
        if (item)
            disconnect(item, nullptr, this, nullptr);
    }
}

void CarouselFlow::setFlexWeights(const QList<int> &weights)
{
    if (m_flexWeights == weights)
        return;
    // the source asserts it (:722)
    if (std::any_of(weights.cbegin(), weights.cend(), [](int weight) { return weight <= 0; })) {
        qmlWarning(this) << "flexWeights takes numbers above 0 only";
        return;
    }
    m_flexWeights = weights;
    emit inputsChanged();
}

void CarouselFlow::setView(QQuickItem *view)
{
    if (m_view == view)
        return;
    if (m_view)
        disconnect(m_view, nullptr, this, nullptr);
    dropScroll();
    m_view = view;
    // of nobody's use where the app tells who moves it
    m_release.setItem(m_told ? nullptr : view);
    followView();
    emit inputsChanged();
}

void CarouselFlow::followView()
{
    if (m_view)
        disconnect(m_view, nullptr, this, nullptr);
    m_followed = m_orientation;
    // Before m_place, which tells that it is somewhere else. By name: Flickable's class is private.
    if (m_view) {
        connect(m_view, isVertical() ? SIGNAL(contentYChanged()) : SIGNAL(contentXChanged()), this,
                SLOT(viewSteps()));
    }
    // before the signals below: they come with the content where it is seen
    m_place.follow(m_view, m_orientation, &m_release);
    if (!m_view)
        return;
    for (const char *signal : { SIGNAL(draggingHorizontallyChanged()),
                                SIGNAL(draggingVerticallyChanged()),
                                SIGNAL(movingHorizontallyChanged()),
                                SIGNAL(movingVerticallyChanged()) })
        connect(m_view, signal, this, SLOT(readMovement()));
}

void CarouselFlow::setContents(QQuickItem *contents)
{
    if (m_contents == contents)
        return;
    if (m_contents)
        disconnect(m_contents, nullptr, this, nullptr);
    m_contents = contents;
    if (contents)
        connect(contents, &QQuickItem::childrenChanged, this, &QQuickItem::polish);
    emit inputsChanged();
}

void CarouselFlow::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size())
        polish();
}

void CarouselFlow::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickItem::itemChange(change, value);
    if (change == ItemSceneChange) {
        disconnect(m_frameWatch);
        // before each picture of the window: only then is it known where everything lies
        if (value.window)
            m_frameWatch = connect(value.window, &QQuickWindow::afterAnimating, this,
                                   &CarouselFlow::placePicture);
    } else if (change == ItemVisibleHasChanged && value.boolValue) {
        shownChanged();
    } else if (change == ItemDevicePixelRatioHasChanged) {
        polish();
    }
}

// The picture of the items begins and ends on a pixel of the screen, wherever the carousel lies:
// between two of them it would be drawn blurred, and the texts in it with it
void CarouselFlow::placePicture()
{
    if (!m_contents || !window() || !isVisible())
        return;
    const double ratio = window()->effectiveDevicePixelRatio();
    // how far the edge is beyond a pixel, and the pixels from there on
    const auto fraction = [ratio](double place) {
        const double pixels = place * ratio;
        const double beyond = pixels - std::floor(pixels);
        return beyond < 0.001 || beyond > 0.999 ? 0.0 : beyond;
    };
    // One more than it may need, so that the size of the texture is the same at every place
    const auto whole = [ratio](double length) { return std::ceil(length * ratio - 0.001) + 1.0; };
    const QPointF origin = mapToScene(QPointF());
    const QPointF beyond(fraction(origin.x()), fraction(origin.y()));
    const QSizeF pixels(whole(width()), whole(height()));
    const QRectF rect(-beyond / ratio, pixels / ratio);
    if (rect == m_pictureRect && pixels.toSize() == m_pictureTexture)
        return;
    m_pictureRect = rect;
    m_pictureTexture = pixels.toSize();
    emit pictureChanged();
}

void CarouselFlow::rowsMoved()
{
    m_stale = true;
    polish();
}

// ------------------------------------------------------------------------- the scroll position

// Whether the first item is at the right or at the lower end: right to left (:751-753, the
// Directionality of the CustomScrollView) and reverse undo each other
bool CarouselFlow::isFlipped() const
{
    return isVertical() ? m_reverse : m_reverse != m_mirrored;
}

qreal CarouselFlow::contentPlace() const
{
    return m_view ? m_view->property(isVertical() ? "contentY" : "contentX").toReal() : 0.0;
}

// Whole steps, so that it does not move with the number of items
double CarouselFlow::middleOf(const CarouselGeometry &geometry)
{
    return std::ceil(room / geometry.step()) * geometry.step();
}

// A flipped one runs from 0 down: so its place does not move with the number of items either, and
// a fling goes on when there are more of them
qreal CarouselFlow::placeOf(double position) const
{
    return m_flipped ? -position : position;
}

void CarouselFlow::setExtents()
{
    const bool vertical = isVertical();
    const double view = vertical ? m_size.height() : m_size.width();
    double last = 0.0;
    if (m_geometry.isValid())
        last = m_geometry.infinite ? 2.0 * middleOf(m_geometry) : m_geometry.maxPosition();
    m_view->setProperty(vertical ? "leftMargin" : "topMargin", 0.0);
    m_view->setProperty(vertical ? "topMargin" : "leftMargin", m_flipped ? last : 0.0);
    const double length = m_flipped ? view : view + last;
    m_view->setProperty("contentWidth", vertical ? m_size.width() : length);
    m_view->setProperty("contentHeight", vertical ? length : m_size.height());
}

void CarouselFlow::write(double position)
{
    m_position = position;
    if (!m_view)
        return;
    const QScopedValueRollback<bool> writing(m_writing, true);
    m_view->setProperty(isVertical() ? "contentY" : "contentX", placeOf(position));
}

CarouselGeometry CarouselFlow::geometry(const QList<QPointer<QQuickItem>> &children) const
{
    CarouselGeometry geometry;
    geometry.viewport = isVertical() ? height() : width();
    geometry.count = m_rows >= 0 ? m_rows : int(children.size());
    geometry.infinite = m_infinite;
    geometry.itemExtent = m_itemExtent > 0.0 ? m_itemExtent : 0.0;
    geometry.weights = m_flexWeights;
    geometry.shrinkExtent = std::max(0.0, m_shrinkExtent);
    geometry.consumeMaxWeight = m_consumeMaxWeight;
    return geometry;
}

// The item that leads stays where it was, also in part, when the size, the extent, the weights or
// the number of items change (:1687-1731, 1817-1843)
double CarouselFlow::positionAfter(const CarouselGeometry &after, double before) const
{
    double item = m_initialItem;
    if (m_begun) {
        item = m_geometry.rowAt(before);
        item = CarouselGeometry::itemAfter(item, m_geometry, after);
    }
    item = std::max(0.0, item);
    if (after.infinite)
        return middleOf(after) + std::fmod(item, after.count) * after.step();
    return std::min(item * after.step(), after.maxPosition());
}

// What Qt draws for the layers of the items: it lies beside them, follows them by itself and is
// none (Item.layer: a ShaderEffectSource of the item, and the effect, which has that one in the
// property layer.samplerName). By their names: the classes are private.
QList<QQuickItem *> CarouselFlow::layersIn(const QList<QQuickItem *> &items)
{
    QList<QQuickItem *> layers;
    for (QQuickItem *source : items) {
        if (!source->inherits("QQuickShaderEffectSource"))
            continue;
        const auto *item = source->property("sourceItem").value<QQuickItem *>();
        const auto *layer = items.contains(item)
                ? item->property("layer").value<QObject *>() : nullptr;
        if (!layer || !layer->property("enabled").toBool())
            continue;
        layers.append(source);
        const QByteArray name = layer->property("samplerName").toByteArray();
        for (QQuickItem *effect : items) {
            if (effect->property(name.constData()).value<QObject *>() == source)
                layers.append(effect);
        }
    }
    return layers;
}

void CarouselFlow::updatePolish()
{
    if (!m_view || !m_pin || !m_pictures || !m_contents || !m_buttons)
        return;
    m_placing = true;
    QList<QPointer<QQuickItem>> children;
    const QList<QQuickItem *> items = m_contents->childItems();
    const QList<QQuickItem *> layers = layersIn(items);
    for (QQuickItem *item : items) {
        if (item->inherits("QQuickRepeater") || layers.contains(item))
            continue;
        if (m_rows < 0)
            children.append(item);
        else if (!itemIsShown(item))
            item->setVisible(false); // the model wins
    }
    if (children != m_children) {
        m_children = children;
        for (const QPointer<QQuickItem> &child : std::as_const(m_children)) {
            if (!itemIsShown(child))
                child->setVisible(false);
        }
        m_stale = true;
    }
    if (m_framesSplash != m_enableSplash) {
        m_framesSplash = m_enableSplash;
        dropFrames();
    }

    if (m_followed != m_orientation)
        followView();

    CarouselGeometry after = geometry(m_children);
    after.base = m_geometry.base;
    CarouselGeometry sameItems = after;
    sameItems.count = m_geometry.count;
    const bool scrolled = m_scrolling;
    const bool relaid = sameItems != m_geometry || size() != m_size || isFlipped() != m_flipped
            || m_laidOut != m_orientation || !after.isValid() || !m_geometry.isValid();
    const bool otherItems = after != m_geometry;
    if (relaid && (otherItems || size() != m_size || isFlipped() != m_flipped
                   || m_laidOut != m_orientation))
        relayOut(after);
    else if (otherItems)
        changeCount(after);
    const bool otherCount = m_count != after.count;
    m_count = after.count;
    m_placing = false;
    placeItems();
    m_placing = true;
    for (Frame &frame : m_frames)
        dress(frame);
    m_placing = false;
    if (m_placeAgain)
        placeItems();
    if (std::exchange(m_textsStale, false))
        textsMoved();
    placePicture();
    if (relaid && otherItems && scrolled && m_goalItem >= 0)
        goToItem(m_goalItem, 0);
    else if (!isBusy())
        settle();
    if (otherCount)
        emit countChanged();
}

// Another size, extent or direction: every place is another one
void CarouselFlow::relayOut(const CarouselGeometry &after)
{
    if (m_scroll)
        m_scroll->stop();
    m_scrolling = false;
    if (m_dragging)
        m_restsAsSeen = true;
    m_caughtAt.reset();
    m_restsFrom.reset();
    const double position = after.isValid() ? positionAfter(after, m_position) : 0.0;
    if (m_heldAt && after.isValid())
        m_heldAt = positionAfter(after, *m_heldAt);
    // Nothing to show, a view without a size for example: what was seen is seen again afterwards
    // (_cachedItem, :1682)
    if (after.isValid() || !m_begun || after.count == 0) {
        m_geometry = after;
        // The first item of the list is that at the middle
        m_geometry.base = after.infinite && after.isValid()
                ? int(std::lround(middleOf(after) / after.step()))
                : 0;
        m_begun = m_begun || after.isValid();
    }
    m_size = size();
    m_flipped = isFlipped();
    if (m_laidOut != m_orientation) {
        dropScroll();
        m_laidOut = m_orientation;
    }
    // The Flickable may move its content for its new size, and tells that
    const QScopedValueRollback<bool> writing(m_writing, true);
    m_view->setSize(m_size);
    for (QQuickItem *item : { m_pin.data(), m_pictures.data(), m_contents.data(),
                              m_buttons.data() })
        item->setSize(m_size);
    setExtents();
    m_view->setProperty(isVertical() ? "contentX" : "contentY", 0.0);
    if (after.isValid())
        write(position);
    else if (after.count == 0)
        m_position = 0.0;
}

// More or fewer items, and nothing else: the place is the same one, and what moves it goes on, as
// in the source, whose position hears only of another end
void CarouselFlow::changeCount(const CarouselGeometry &after)
{
    const int number = int(std::floor(m_geometry.itemAt(m_position)));
    const int row = m_geometry.itemOf(number);
    m_geometry = after;
    // The item that leads stays the one it is (deviation: with another number the source goes on
    // to count from its start, so that others are seen)
    if (after.infinite)
        m_geometry.base = number - std::min(row, after.count - 1);
    const QScopedValueRollback<bool> writing(m_writing, true);
    setExtents();
    const double last = after.infinite ? m_position : after.maxPosition();
    if (m_position > last && !m_dragging) {
        const bool animated = m_scrolling && m_goalItem >= 0;
        hold();
        write(last);
        if (animated)
            m_goalItem = -1;
    } else if (m_scrolling && !after.infinite && m_goal > last) {
        // To the new end, from where it is
        const int item = m_goalItem;
        hold();
        if (item >= 0)
            goToItem(item, 300);
    } else if (!isBusy() || m_scrolling) {
        // The Flickable has put it on a whole pixel
        write(m_position);
    }
}

// ------------------------------------------------------------------------- the items

QQuickItem *CarouselFlow::itemAt(int index) const
{
    for (const Frame &frame : m_frames) {
        if (frame.row == index)
            return frame.content;
    }
    return nullptr;
}

QQuickItem *CarouselFlow::contentOf(int row, int copy)
{
    if (m_rows < 0) {
        // One child cannot be seen at two places
        return copy == 0 ? m_children.value(row).data() : nullptr;
    }
    m_given = nullptr;
    emit itemNeeded(row, copy);
    return std::exchange(m_given, nullptr);
}

void CarouselFlow::release(QQuickItem *content)
{
    giveUpFocus(content);
    const QScopedValueRollback<bool> showing(m_showing, true);
    content->setVisible(false);
    if (!m_children.contains(content))
        emit itemReleased(content);
}

CarouselFlow::Frame CarouselFlow::frameFor(int number)
{
    Frame frame;
    if (!m_spare.empty()) {
        frame = m_spare.back();
        m_spare.pop_back();
    } else {
        const QVariantMap flow { { QStringLiteral("flow"), QVariant::fromValue(this) } };
        frame.picture = createModuleItem("CarouselItemPicture", this, flow);
        frame.button = createModuleItem("CarouselItemButton", this, flow);
        if (frame.picture)
            frame.picture->setParentItem(m_pictures);
        if (frame.button) {
            frame.button->setParentItem(m_buttons);
            frame.button->setContainmentMask(new CarouselItemMask(frame.button));
            if (m_enableSplash) {
                frame.ink = new InkOnNeed(frame.button);
                frame.ink->setControl(frame.button);
                frame.ink->setTapDown(
                        frame.button->property("tapDown").value<QObject *>());
                connect(frame.button, SIGNAL(mouseHoveredChanged()), this, SLOT(readHover()));
            }
        }
        dress(frame);
    }
    frame.number = number;
    frame.row = m_geometry.itemOf(number);
    return frame;
}

void CarouselFlow::dress(Frame &frame)
{
    if (frame.ink) {
        frame.ink->setColors(m_overlayColor, m_overlayColor);
        frame.ink->setRadius(m_itemClip ? m_radius : 0.0);
    }
    if (frame.content)
        frame.content->setClip(m_itemClip);
    for (const QQuickItem *item : { frame.button.data(), frame.content.data() }) {
        if (item)
            setMaskRadius(item);
    }
}

void CarouselFlow::setMaskRadius(const QQuickItem *item) const
{
    // An app's own mask stays
    if (auto *mask = qobject_cast<CarouselItemMask *>(item->containmentMask()))
        mask->setRadius(m_itemClip ? m_radius : 0.0);
}

void CarouselFlow::hide(Frame &frame)
{
    frame.content = nullptr;
    if (frame.picture)
        frame.picture->setVisible(false);
    if (frame.button) {
        giveUpFocus(frame.button);
        frame.button->setVisible(false);
    }
}

void CarouselFlow::dropFrames()
{
    for (std::vector<Frame> *frames : { &m_frames, &m_spare }) {
        for (Frame &frame : *frames) {
            if (frame.content)
                release(frame.content);
            hide(frame);
            for (QQuickItem *item : { frame.picture.data(), frame.button.data() }) {
                if (item)
                    item->deleteLater();
            }
        }
        frames->clear();
    }
}

void CarouselFlow::readHover()
{
    for (const Frame &frame : m_frames) {
        if (frame.ink)
            frame.ink->setHovered(frame.button->property("mouseHovered").toBool());
    }
}

// Which items there are to be seen has changed, or which items those are
void CarouselFlow::showItems(const CarouselGeometry::Places &places)
{
    m_stale = false;
    QVarLengthArray<QPointer<QQuickItem>, 16> before;
    std::vector<Frame> kept;
    for (Frame &frame : m_frames) {
        if (frame.content)
            before.append(frame.content);
        const bool seen = std::any_of(places.cbegin(), places.cend(),
                                      [&frame](const CarouselGeometry::Place &place) {
                                          return place.number == frame.number;
                                      });
        if (seen && frame.row == m_geometry.itemOf(frame.number)) {
            kept.push_back(frame);
        } else {
            hide(frame);
            m_spare.push_back(frame);
        }
    }
    m_frames.clear();
    for (const CarouselGeometry::Place &place : places) {
        const auto same = std::find_if(kept.cbegin(), kept.cend(), [&place](const Frame &frame) {
            return frame.number == place.number;
        });
        if (same != kept.cend()) {
            m_frames.push_back(*same);
            continue;
        }
        Frame frame = frameFor(place.number);
        // the first one of its row that is free
        frame.copy = 0;
        const auto taken = [&frame](const Frame &other) {
            return other.row == frame.row && other.copy == frame.copy;
        };
        while (std::any_of(kept.cbegin(), kept.cend(), taken)
               || std::any_of(m_frames.cbegin(), m_frames.cend(), taken))
            ++frame.copy;
        m_frames.push_back(frame);
    }

    // A child is at the first of the places of its row; the model has one for each
    if (m_rows < 0) {
        for (size_t i = 0; i < m_frames.size(); ++i) {
            m_frames[i].copy = int(std::count_if(m_frames.cbegin(), m_frames.cbegin() + i,
                                                 [this, i](const Frame &other) {
                                                     return other.row == m_frames[i].row;
                                                 }));
        }
    }

    // Asked for again also where nothing has changed: the model answers with the same item then
    QQuickItem *button = nullptr;
    QQuickItem *sibling = nullptr;
    QQuickItem *picture = nullptr;
    for (Frame &frame : m_frames) {
        QQuickItem *content = contentOf(frame.row, frame.copy);
        const bool other = content != frame.content;
        frame.content = content;
        if (content) {
            if (content->parentItem() != m_contents)
                content->setParentItem(m_contents);
            content->setClip(m_itemClip);
            if (!content->containmentMask())
                content->setContainmentMask(new CarouselItemMask(content));
            setMaskRadius(content);
            const QScopedValueRollback<bool> showing(m_showing, true);
            content->setVisible(true);
            // The keyboard goes from item to item in this order
            if (m_rows >= 0 && sibling)
                content->stackAfter(sibling);
            sibling = content;
        }
        if (frame.picture) {
            frame.picture->setVisible(true);
            // The shadow of one falls on those before it
            if (picture)
                frame.picture->stackAfter(picture);
            picture = frame.picture;
        }
        if (!frame.button)
            continue;
        frame.button->setProperty("row", frame.row);
        if (other)
            tellTexts(frame);
        frame.button->setVisible(true);
        if (button)
            frame.button->stackAfter(button);
        button = frame.button;
    }
    for (const QPointer<QQuickItem> &content : std::as_const(before)) {
        if (content && !itemIsShown(content))
            release(content);
    }
}

bool CarouselFlow::itemIsShown(const QQuickItem *content) const
{
    return std::any_of(m_frames.cbegin(), m_frames.cend(),
                       [content](const Frame &frame) { return frame.content == content; });
}

// A handler of the app's in an item, for its size or for that it is there, may scroll the carousel:
// that waits until all of them have their places
void CarouselFlow::placeItems()
{
    if (m_placing) {
        m_placeAgain = true;
        return;
    }
    // One that never comes to an end is left where it is
    for (int turns = 0; turns < 8; ++turns) {
        m_placeAgain = false;
        {
            const QScopedValueRollback<bool> placing(m_placing, true);
            placeOnce();
        }
        if (!m_placeAgain)
            break;
    }
    const int leading = m_geometry.count > 0 ? m_geometry.leadingItem(m_position) : 0;
    if (m_leadingItem != leading) {
        m_leadingItem = leading;
        emit leadingItemChanged();
    }
}

void CarouselFlow::placeOnce()
{
    if (!m_view || !m_pin || !m_pictures || !m_contents || !m_buttons)
        return;
    // Another size: the next polish knows
    if (m_geometry.viewport != (isVertical() ? height() : width()))
        return;
    CarouselGeometry::Places places;
    m_geometry.place(m_position, places);
    const bool same = !m_stale && places.size() == int(m_frames.size())
            && std::equal(places.cbegin(), places.cend(), m_frames.cbegin(),
                          [](const CarouselGeometry::Place &place, const Frame &frame) {
                              return place.number == frame.number;
                          });
    if (!same)
        showItems(places);

    const qreal place = contentPlace();
    m_pin->setPosition(isVertical() ? QPointF(0.0, place) : QPointF(place, 0.0));
    for (qsizetype i = 0; i < places.size(); ++i) {
        const Frame &frame = m_frames.at(size_t(i));
        const double extent = places.at(i).extent;
        const double offset = m_flipped ? m_geometry.viewport - places.at(i).offset - extent
                                        : places.at(i).offset;
        const QRectF box = isVertical() ? QRectF(0.0, offset, width(), extent)
                                        : QRectF(offset, 0.0, extent, height());
        const QPointF origin = box.topLeft() + QPointF(m_leftPadding, m_topPadding);
        const QSizeF size(std::max(0.0, box.width() - m_leftPadding - m_rightPadding),
                          std::max(0.0, box.height() - m_topPadding - m_bottomPadding));
        for (QQuickItem *item : { frame.content.data(), frame.picture.data(),
                                  frame.button.data() }) {
            if (item) {
                item->setPosition(origin);
                item->setSize(size);
            }
        }
    }
}

// What a screen reader is told of an item, for its button: the name the app gave it with
// Accessible.name, else the names and the texts that are shown in it, one to a line
void CarouselFlow::collectSaid(const QQuickItem *item, QStringList &said)
{
    connect(item, &QQuickItem::visibleChanged, this, &CarouselFlow::shownChanged,
            Qt::UniqueConnection);
    connect(item, &QQuickItem::childrenChanged, this, &CarouselFlow::shownChanged,
            Qt::UniqueConnection);
    if (!item->isVisible())
        return;
    // by name: the class is private. An attached object is a child of what it belongs to.
    const QObjectList &objects = item->children();
    for (const QObject *object : objects) {
        if (!object->inherits("QQuickAccessibleAttached"))
            continue;
        connect(object, SIGNAL(nameChanged()), this, SLOT(textsMoved()), Qt::UniqueConnection);
        const QString name = object->property("name").toString();
        if (!name.isEmpty()) {
            said.append(name);
            return;
        }
    }
    if (item->inherits("QQuickText")) {
        connect(item, SIGNAL(textChanged(QString)), this, SLOT(textsMoved()),
                Qt::UniqueConnection);
        const QString text = item->property("text").toString();
        if (!text.isEmpty())
            said.append(text);
    }
    const QList<QQuickItem *> children = item->childItems();
    for (const QQuickItem *child : children)
        collectSaid(child, said);
}

void CarouselFlow::tellTexts(const Frame &frame)
{
    if (!frame.button)
        return;
    QStringList said;
    if (frame.content)
        collectSaid(frame.content, said);
    frame.button->setProperty("said", said.join(u'\n'));
}

// An item says something else: rare, so all that are seen are asked
void CarouselFlow::textsMoved()
{
    for (const Frame &frame : m_frames)
        tellTexts(frame);
}

// What is not shown says nothing, and in a page that is hidden nothing is. Many at once change
// with that page, so the next polish asks them. An item that comes in is asked at once.
void CarouselFlow::shownChanged()
{
    if (m_showing)
        return;
    m_textsStale = true;
    polish();
}

bool CarouselFlow::moveFocus(int key, QQuickItem *button)
{
    int step = 0;
    if (key == (isVertical() ? Qt::Key_Down : Qt::Key_Right))
        step = 1;
    else if (key == (isVertical() ? Qt::Key_Up : Qt::Key_Left))
        step = -1;
    if (step == 0)
        return false;
    if (m_flipped)
        step = -step;
    for (size_t i = 0; i < m_frames.size(); ++i) {
        if (m_frames.at(i).button != button)
            continue;
        const size_t to = i + size_t(step);
        if (to >= m_frames.size() || !m_frames.at(to).button)
            return false;
        m_frames.at(to).button->forceActiveFocus(step > 0 ? Qt::TabFocusReason
                                                          : Qt::BacktabFocusReason);
        return true;
    }
    return false;
}

// ------------------------------------------------------------------------- who moves it

void CarouselFlow::readMovement()
{
    if (m_told || !m_view)
        return;
    const bool dragging = m_view->property("dragging").toBool();
    const bool moving = m_view->property("moving").toBool();
    if (m_dragging && !dragging) {
        const double velocity = m_orientation == Qt::Vertical ? m_release.y() : m_release.x();
        // the content goes against the finger
        m_velocity = m_flipped ? velocity : -velocity;
        const FingerWay &way = m_release.liftedWay();
        if (m_release.wasAlone() && way.began() && !m_restsAsSeen) {
            if (isDragOf(m_orientation, m_rivals, way)) {
                m_restsFrom = positionOf(way);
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
void CarouselFlow::fingerCameDown()
{
    if (!m_release.wasAlone())
        return;
    // An app has written the place on the way: it has come to rest there, and nobody has told
    if (m_scrolling && !m_scroll->isRunning())
        m_scrolling = false;
    m_caughtAt = m_scrolling ? std::optional(m_position) : std::nullopt;
    m_heldAt = m_caughtAt;
    m_pressPlace = contentPlace();
    m_seenAt.reset();
}

// Whoever has moved it. The first step of a drag comes before the Flickable says that it drags. It
// goes to the place of the press, or to an end where that place is beyond it.
void CarouselFlow::viewSteps()
{
    m_seenAt.reset();
    if (std::abs(contentPlace() - m_pressPlace) > nothing)
        m_seenAt = m_position;
}

// As in TabPages (tabs/tabpages.cpp): it goes on from where it is seen, and one that was on its way
// by itself goes back to where the finger came down on it. One that the Flickable moves is held by
// it. On which item it rests goes by where it was seen, also where the Flickable takes it back.
void CarouselFlow::beginDrag()
{
    const std::optional<double> caughtAt = std::exchange(m_caughtAt, std::nullopt);
    m_caught = caughtAt.has_value();
    m_restsAsSeen = m_moving;
    if (caughtAt && *caughtAt != m_position) {
        write(*caughtAt);
        placeItems();
    }
    const double seenAt = std::exchange(m_seenAt, std::nullopt).value_or(m_position);
    m_draggedFrom = caughtAt.value_or(seenAt);
}

void CarouselFlow::setDragging(bool dragging)
{
    m_told = true;
    m_release.setItem(nullptr);
    changeDragging(dragging);
}

void CarouselFlow::setMoving(bool moving)
{
    m_told = true;
    m_release.setItem(nullptr);
    changeMoving(moving);
}

void CarouselFlow::changeDragging(bool dragging)
{
    if (m_dragging == dragging)
        return;
    m_dragging = dragging;
    if (dragging)
        hold();
    emit draggingChanged();
    settle();
}

void CarouselFlow::changeMoving(bool moving)
{
    if (m_moving == moving)
        return;
    m_moving = moving;
    if (moving)
        hold();
    emit movingChanged();
    settle();
}

// Somebody else has it
void CarouselFlow::hold()
{
    m_scrolling = false;
    if (m_scroll)
        m_scroll->stop();
    if (m_dragging) {
        m_velocity = 0.0;
        m_restsFrom.reset();
    }
}

// As in TabPages (tabs/tabpages.cpp)
bool CarouselFlow::childMouseEventFilter(QQuickItem *item, QEvent *event)
{
    if (event->type() == QEvent::TouchBegin) {
        m_takenFromTheFinger = false;
        m_rivals = rivalsOf(m_view, m_orientation, isBusy() ? m_view.data() : item);
    }
    // m_told: as there
    if (!m_told && m_itemSnapping
        && m_late.endsWith(item, event, m_rivals, m_release.liftedWay(), m_release.wasAlone())) {
        // An app has written the place while it was on its way, which ends that and tells nobody:
        // as in viewMoved()
        const bool written = m_heldAt && m_scrolling && !m_scroll->isRunning();
        if (!m_takenFromTheFinger && !written)
            takeLateDrag();
        if (item != m_view) {
            event->accept();
            return true;
        }
    }
    return QQuickItem::childMouseEventFilter(item, event);
}

// Where the source's carousel is after that way of a finger
double CarouselFlow::positionOf(const FingerWay &finger) const
{
    const bool fromThePress = m_caught && !m_rivals.aroundAcross && !m_rivals.aroundAlong;
    const QPointF way = fromThePress ? finger.sincePress() : finger.sinceBegan();
    const double along = isVertical() ? way.y() : way.x();
    const double position = m_draggedFrom + (m_flipped ? along : -along);
    return m_geometry.infinite ? position : std::clamp(position, 0.0, m_geometry.maxPosition());
}

// Only where there is something to scroll (latedrag.h), and so the items have been laid out
void CarouselFlow::takeLateDrag()
{
    m_caughtAt = m_heldAt;
    // the last step was none of this drag: an app may have written the place under the finger
    m_seenAt.reset();
    beginDrag();
    changeDragging(true);
    if (m_told)
        return;
    const double sign = m_flipped ? 1.0 : -1.0;
    write(positionOf(m_release.liftedWay()));
    placeItems();
    m_velocity = sign * (isVertical() ? m_release.y() : m_release.x());
    changeDragging(false);
}

void CarouselFlow::viewMoved()
{
    if (m_writing || !m_geometry.isValid())
        return;
    if (!m_dragging && m_view->property("dragging").toBool())
        m_seenAt = m_position;
    m_position = placeOf(contentPlace());
    placeItems();
    if (m_scrolling) {
        if (std::abs(m_position - m_goal) <= nothing)
            rest(m_goal);
        return;
    }
    // The first step of a Flickable's drag where it goes back to the press (draggedplace.h), which
    // it tells after it, or somebody who has written the place: the next polish knows
    if (isBusy())
        return;
    // The drag that has begun with the press ends with that (flutter:
    // widgets/scroll_position_with_single_context.dart:121, 197-198). With a list or pages around
    // it the source's drag begins later than the press, and can go on from there: not here.
    if (m_heldAt)
        m_takenFromTheFinger = true;
    polish();
}

// It may be the one that tells of a step just now
void CarouselFlow::dropScroll()
{
    if (!m_scroll)
        return;
    m_scroll->stop();
    m_scroll.release()->deleteLater();
}

// Nobody moves it any more: on to an item (CarouselScrollPhysics.createBallisticSimulation(),
// :1556-1578), or it stays
void CarouselFlow::settle()
{
    // A Flickable that moves by itself ends that as it is written to, before it has the new place:
    // whoever lays it out anew lets it settle afterwards
    if (isBusy() || m_writing)
        return;
    // Without a size they are of no use later
    const double velocity = std::exchange(m_velocity, 0.0);
    const double from = std::exchange(m_restsFrom, std::nullopt).value_or(m_position);
    if (!m_view || !m_geometry.isValid())
        return;
    if (!m_itemSnapping) {
        rest(m_position);
        return;
    }
    // At an end the Flickable takes it back (:1564-1567), unless it alone has gone there
    const double last = m_geometry.maxPosition();
    if (!m_geometry.infinite
        && ((velocity <= 0.0 && m_position <= 0.0 && from <= 0.0)
            || (velocity >= 0.0 && m_position >= last && from >= last))) {
        rest(m_position);
        return;
    }
    // What the finger has brought to the last place stays there, whether that is an item's or not
    // (:1564-1567), and the Flickable may be some pixels behind it
    const bool atTheEnd = !m_geometry.infinite && velocity >= 0.0 && from >= last;
    // Tolerance.velocity (flutter: widgets/scroll_physics.dart:442)
    const double ratio = window() ? window()->effectiveDevicePixelRatio() : 1.0;
    m_goal = atTheEnd ? last
                      : m_geometry.positionToRestOn(from, velocity, 1.0 / (0.050 * ratio));
    m_goalItem = -1;
    if (std::abs(m_goal - m_position) <= nothing) {
        rest(m_goal);
        return;
    }
    if (!m_scroll)
        m_scroll = std::make_unique<FlickableScroll>(m_view, m_orientation, 300, easeCurve);
    m_scrolling = true;
    if (!m_scroll->scrollTo(placeOf(m_goal), restSpring(m_macOS), m_flipped ? -velocity : velocity))
        m_scrolling = false;
}

void CarouselFlow::animateToItem(int index, int duration)
{
    m_takenFromTheFinger = true;
    goToItem(index, duration);
}

void CarouselFlow::goToItem(int index, int duration)
{
    // a finger has it
    if (m_dragging || !m_view || !m_geometry.isValid())
        return;
    if (m_moving) {
        emit contentTaken();
        if (!m_told)
            QMetaObject::invokeMethod(m_view, "cancelFlick");
    }
    m_caughtAt.reset();
    m_goal = m_geometry.positionOf(index, m_position);
    m_goalItem = index;
    if (duration <= 0 || std::abs(m_goal - m_position) <= nothing) {
        rest(m_goal);
        return;
    }
    dropScroll();
    m_scroll = std::make_unique<FlickableScroll>(m_view, m_orientation, duration, easeCurve);
    m_scrolling = true;
    if (m_scroll->scrollTo(placeOf(m_goal), true))
        m_scroll->takeOver();
    else
        m_scrolling = false;
}

void CarouselFlow::rest(double position)
{
    m_caughtAt.reset();
    m_scrolling = false;
    if (m_scroll)
        m_scroll->stop();
    if (m_geometry.infinite) {
        // Back to the middle, by whole cycles: the same items at the same places
        const double middle = middleOf(m_geometry);
        const int cycles = int(std::floor((position - middle) / m_geometry.cycle()));
        if (cycles != 0) {
            position -= cycles * m_geometry.cycle();
            for (Frame &frame : m_frames)
                frame.number -= cycles * m_geometry.count;
        }
    }
    if (position != m_position) {
        write(position);
        placeItems();
    }
}

} // namespace Material3
