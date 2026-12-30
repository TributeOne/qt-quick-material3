// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the state of its CarouselView, its CarouselController
// and its _CarouselPosition (carousel.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// A line number without a file is one of carousel.dart, as in "(:1529)".

#pragma once

#include "carouselgeometry.h"
#include "gesture/draggedplace.h"
#include "gesture/latedrag.h"
#include "gesture/pointervelocity.h"

#include <QtGui/QColor>
#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QList>
#include <QtCore/QPointer>

#include <memory>
#include <optional>
#include <vector>

namespace Material3 {

class FlickableScroll;
class InkOnNeed;

// What CarouselView.qml is built on: which items are seen, where they lie and what they come to
// rest on. Not for apps.
//
// The items do not move with the content of the Flickable. pin is an item in it that is kept over
// the view, and what is seen has its place in there, so that a place far along an infinite
// carousel is as exact as any other. In it lie, from below: pictures, what is painted for each
// item (CarouselItemPicture.qml), contents, the items themselves, and buttons, what takes a tap
// for each (CarouselItemButton.qml); without enableSplash buttons is below contents. Pictures and
// buttons are made for as many items as are seen and then used again for the next ones. A
// scroll makes none.
//
// The items are the children of contents, or come from a model: itemNeeded() asks for one and is
// answered with give() before it returns, itemReleased() gives it back.
class CarouselFlow : public QQuickItem
{
    Q_OBJECT
    // The interface for apps, described in CarouselView.qml
    Q_PROPERTY(qreal itemExtent MEMBER m_itemExtent NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QList<int> flexWeights READ flexWeights WRITE setFlexWeights NOTIFY inputsChanged
                       FINAL)
    Q_PROPERTY(qreal shrinkExtent MEMBER m_shrinkExtent NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool consumeMaxWeight MEMBER m_consumeMaxWeight NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool itemSnapping MEMBER m_itemSnapping NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool infinite MEMBER m_infinite NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool reverse MEMBER m_reverse NOTIFY inputsChanged FINAL)
    Q_PROPERTY(Qt::Orientation orientation MEMBER m_orientation NOTIFY inputsChanged FINAL)
    Q_PROPERTY(int initialItem MEMBER m_initialItem NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool enableSplash MEMBER m_enableSplash NOTIFY inputsChanged FINAL)
    // These two with signals of their own: a binding reads both, and what sets the one while it
    // reads the other would be a loop
    Q_PROPERTY(bool itemClip MEMBER m_itemClip NOTIFY itemClipChanged FINAL)
    Q_PROPERTY(qreal radius MEMBER m_radius NOTIFY radiusChanged FINAL)
    Q_PROPERTY(QColor overlayColor MEMBER m_overlayColor NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal leftPadding MEMBER m_leftPadding NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal topPadding MEMBER m_topPadding NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal rightPadding MEMBER m_rightPadding NOTIFY inputsChanged FINAL)
    Q_PROPERTY(qreal bottomPadding MEMBER m_bottomPadding NOTIFY inputsChanged FINAL)
    Q_PROPERTY(int count READ count NOTIFY countChanged FINAL)
    Q_PROPERTY(int leadingItem READ leadingItem NOTIFY leadingItemChanged FINAL)
    Q_PROPERTY(bool dragging READ isDragging WRITE setDragging NOTIFY draggingChanged FINAL)
    Q_PROPERTY(bool moving READ isMoving WRITE setMoving NOTIFY movingChanged FINAL)
    // For CarouselView.qml: what comes to it now is of two fingers on a touchpad (ReleaseVelocity).
    // Never true where an app sets dragging or moving itself: the Flickable's place can become
    // 0 / 0 there under a touchpad (CarouselView.qml), unless it is not interactive.
    Q_PROPERTY(bool panned READ isPanned NOTIFY pannedChanged FINAL)
    // From CarouselView.qml
    Q_PROPERTY(QQuickItem *view READ view WRITE setView NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QQuickItem *pin MEMBER m_pin NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QQuickItem *pictures MEMBER m_pictures NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QQuickItem *contents READ contents WRITE setContents NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QQuickItem *buttons MEMBER m_buttons NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool mirrored MEMBER m_mirrored NOTIFY inputsChanged FINAL)
    // Whose spring and velocity of a finger (gesture/scrollfling.h): a desktop's of Apple, iOS's,
    // or those of the others
    Q_PROPERTY(bool macOS MEMBER m_macOS NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool iOS MEMBER m_iOS NOTIFY inputsChanged FINAL)
    // The rectangle of the items that their picture holds, and how many pixels that is: from a
    // pixel of the screen on and whole ones, so that each is one pixel of the picture
    Q_PROPERTY(QRectF pictureRect READ pictureRect NOTIFY pictureChanged FINAL)
    Q_PROPERTY(QSize pictureTexture READ pictureTexture NOTIFY pictureChanged FINAL)
    // The rows of the model, -1 without one
    Q_PROPERTY(int rows MEMBER m_rows NOTIFY inputsChanged FINAL)
    QML_ELEMENT

public:
    explicit CarouselFlow(QQuickItem *parent = nullptr);
    ~CarouselFlow() override;

    QList<int> flexWeights() const { return m_flexWeights; }
    void setFlexWeights(const QList<int> &weights);
    int count() const { return m_count; }
    int leadingItem() const { return m_leadingItem; }
    bool isDragging() const { return m_dragging; }
    void setDragging(bool dragging);
    bool isMoving() const { return m_moving; }
    void setMoving(bool moving);
    bool isPanned() const { return m_release.isPanned(); }
    QQuickItem *view() const { return m_view; }
    void setView(QQuickItem *view);
    QQuickItem *contents() const { return m_contents; }
    void setContents(QQuickItem *contents);
    QRectF pictureRect() const { return m_pictureRect; }
    QSize pictureTexture() const { return m_pictureTexture; }

    // CarouselController.animateToItem() (:1983), along its default Curves.ease; at once without
    // a duration
    Q_INVOKABLE void animateToItem(int index, int duration = 300);
    // The item at a place in the list while it is seen, else null
    Q_INVOKABLE QQuickItem *itemAt(int index) const;

    // The answer to itemNeeded()
    Q_INVOKABLE void give(QQuickItem *item) { m_given = item; }
    // The model has others, or the same ones at other places
    Q_INVOKABLE void rowsMoved();
    // An arrow key on the button of an item: to the one beside it that is seen. False where there
    // is none.
    Q_INVOKABLE bool moveFocus(int key, QQuickItem *button);

signals:
    void inputsChanged();
    void itemClipChanged();
    void radiusChanged();
    void pictureChanged();
    void countChanged();
    // The source's onIndexChanged
    void leadingItemChanged();
    void draggingChanged();
    void movingChanged();
    void pannedChanged();
    // The source's onTap
    void tapped(int index);
    // copy: an infinite carousel may show a row more than once, each time another item
    void itemNeeded(int row, int copy);
    void itemReleased(QQuickItem *item);
    // The carousel moves by itself from here on: a scroller that still moves it lets go
    void contentTaken();

protected:
    void updatePolish() override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    bool childMouseEventFilter(QQuickItem *item, QEvent *event) override;

private slots:
    void readMovement();
    void viewSteps();
    void viewMoved();
    void fingerCameDown();
    void readHover();
    void textsMoved();
    void shownChanged();
    void placePicture();

private:
    // What is made for an item that is seen
    struct Frame
    {
        int number = 0;
        int row = 0;
        int copy = 0;
        QPointer<QQuickItem> content;
        QPointer<QQuickItem> picture;
        QPointer<QQuickItem> button;
        InkOnNeed *ink = nullptr;
    };

    bool isFlipped() const;
    bool isVertical() const { return m_orientation == Qt::Vertical; }
    qreal contentPlace() const;
    // The Flickable's place for a scroll position and the other way round
    qreal placeOf(double position) const;
    void write(double position);
    CarouselGeometry geometry(const QList<QPointer<QQuickItem>> &children) const;
    double positionAfter(const CarouselGeometry &after, double before) const;
    void setExtents();
    void changeCount(const CarouselGeometry &after);
    void relayOut(const CarouselGeometry &after);
    // Where an infinite carousel begins, and its middle
    static double middleOf(const CarouselGeometry &geometry);
    void followView();

    static QList<QQuickItem *> layersIn(const QList<QQuickItem *> &items);
    void placeItems();
    void placeOnce();
    void showItems(const CarouselGeometry::Places &places);
    Frame frameFor(int number);
    void hide(Frame &frame);
    bool itemIsShown(const QQuickItem *content) const;
    void dropFrames();
    QQuickItem *contentOf(int row, int copy);
    void release(QQuickItem *content);
    void dress(Frame &frame);
    void setMaskRadius(const QQuickItem *item) const;
    void tellTexts(const Frame &frame);
    void collectSaid(const QQuickItem *item, QStringList &said);

    bool isBusy() const { return m_dragging || m_moving || m_scrolling; }
    void changeDragging(bool dragging);
    void changeMoving(bool moving);
    void beginDrag();
    void hold();
    void settle();
    double positionOf(const FingerWay &finger) const;
    void takeLateDrag();
    void goToItem(int index, int duration);
    void rest(double position);
    void dropScroll();

    qreal m_itemExtent = 0.0;
    QList<int> m_flexWeights;
    qreal m_shrinkExtent = 0.0;
    bool m_consumeMaxWeight = true;
    bool m_itemSnapping = false;
    bool m_infinite = false;
    bool m_reverse = false;
    Qt::Orientation m_orientation = Qt::Horizontal;
    int m_initialItem = 0;
    bool m_enableSplash = true;
    bool m_itemClip = true;
    qreal m_radius = 0.0;
    QColor m_overlayColor;
    qreal m_leftPadding = 0.0;
    qreal m_topPadding = 0.0;
    qreal m_rightPadding = 0.0;
    qreal m_bottomPadding = 0.0;
    bool m_mirrored = false;
    bool m_macOS = false;
    bool m_iOS = false;
    int m_rows = -1;
    QPointer<QQuickItem> m_view;
    QPointer<QQuickItem> m_pin;
    QPointer<QQuickItem> m_pictures;
    QPointer<QQuickItem> m_contents;
    QPointer<QQuickItem> m_buttons;

    // As it was laid out last
    CarouselGeometry m_geometry;
    QSizeF m_size;
    bool m_flipped = false;
    Qt::Orientation m_laidOut = Qt::Horizontal;
    // Whether initialItem has been taken: from then on the position is the scroll's
    bool m_begun = false;
    double m_position = 0.0;
    int m_leadingItem = 0;
    int m_count = 0;
    bool m_writing = false;
    // What an app does from a handler of an item, while the items are gone through, waits
    bool m_placing = false;
    bool m_placeAgain = false;

    QRectF m_pictureRect;
    QSize m_pictureTexture;
    QMetaObject::Connection m_frameWatch;

    QList<QPointer<QQuickItem>> m_children;
    std::vector<Frame> m_frames; // in the order of their numbers
    std::vector<Frame> m_spare;
    bool m_framesSplash = true;
    // The contents are to be asked for again
    bool m_stale = false;
    bool m_textsStale = false;
    // An item is shown or hidden by the scroll
    bool m_showing = false;
    QPointer<QQuickItem> m_given;

    // Whether dragging and moving come from the app
    bool m_told = false;
    bool m_dragging = false;
    bool m_moving = false;
    // At the end of a drag, in units a second along the scroll
    double m_velocity = 0.0;
    ReleaseVelocity m_release;
    DraggedPlace m_place;
    LateDrag m_late;
    // The way m_place follows. It may be another one than was laid out.
    Qt::Orientation m_followed = Qt::Horizontal;
    // Who else hears the finger
    FingerRivals m_rivals;
    // Where it was as a finger came down on it on its way by itself, until it has come to rest,
    // goes another way or is laid out anew
    std::optional<double> m_caughtAt;
    // Where the content was as the finger came down
    double m_pressPlace = 0.0;
    // Where it was seen before the last step, which may be the first one of a drag. None where that
    // step has gone to the place of the press: that one is DraggedPlace's to tell.
    std::optional<double> m_seenAt;
    // Where it was seen as the drag began
    double m_draggedFrom = 0.0;
    // The drag has caught it on its way
    bool m_caught = false;
    // It rests by what is seen: the drag has caught it as it came back from over an end, where a
    // finger moves it less than its own way (widgets/scroll_physics.dart:736, 739-751), or it was
    // laid out anew since, and the finger's way before that is in another measure
    bool m_restsAsSeen = false;
    // For a late drag (gesture/latedrag.h), which has begun with the press: m_caughtAt, also where
    // it has come to rest under the finger since, and in the measure it is laid out in
    std::optional<double> m_heldAt;
    // An app has sent it to an item since a finger came down, as in TabPages::wayBegan(), or has
    // written the place of one that the finger had caught and that has come to rest since
    bool m_takenFromTheFinger = false;
    // Where the source has it at the lift. The Flickable is behind it by the moves it takes to
    // begin, and this alone says on which item it rests.
    std::optional<double> m_restsFrom;
    // On its way by itself to m_goal, which shows m_goalItem, or -1 where it comes to rest
    std::unique_ptr<FlickableScroll> m_scroll;
    bool m_scrolling = false;
    double m_goal = 0.0;
    int m_goalItem = -1;
};

} // namespace Material3
