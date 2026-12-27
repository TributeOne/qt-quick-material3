// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): its
// ButtonGroup, the scope of its children and the shapes of the buttons of a connected group
// (commonMain/androidx/compose/material3/ButtonGroup.kt,
// commonMain/androidx/compose/material3/tokens/ConnectedButtonGroupSmallTokens.kt), and which
// shape a toggle button has in which state (commonMain/androidx/compose/material3/
// ToggleButton.kt). Copyright 2024 The Android Open Source Project. Copyright 2025 The
// Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: BG is compose material3: ButtonGroup.kt, CT compose material3:
// tokens/ConnectedButtonGroupSmallTokens.kt, TB compose material3: ToggleButton.kt.

#pragma once

#include "buttongroupmeasure.h"

#include "buttons/cornershapemotion.h"
#include "motion/motionclock.h"
#include "wrap/childlayout.h"

#include <QtQml/qqml.h>
#include <QtQml/qqmllist.h>
#include <QtQml/qqmlregistration.h>
#include <QtCore/QMetaProperty>
#include <QtCore/QPointer>

#include <array>
#include <memory>
#include <optional>
#include <unordered_map>

namespace Material3 {

class ButtonGroupLayout;

// What a child of a MaterialButtonGroup says of itself, the modifiers of the origin's
// ButtonGroupScope (BG:817-859) as attached properties:
//
//     MaterialButtonGroup {
//         width: parent.width
//
//         FilledButton { text: qsTr("Save"); ButtonGroupItem.weight: 1 }
//         IconButton { icon.name: "share"; ButtonGroupItem.animateWidth: false }
//     }
//
// - weight: Modifier.weight (BG:826-828), the share of what the children without one leave of
//   the group's width; 0, the default, is none.
// - animateWidth: Modifier.animateWidth (BG:837-851), whether the child grows while it is
//   pressed and lets its neighbors give way. Unless it is set, a child of a standard group
//   does, as the buttons the origin's scope makes itself do (BG:1096-1103, 1168-1175), and a
//   child of a connected group does not. Set to undefined it is that default again.
// - compressionLimit: how much a neighbor that grows may take of this child's width
//   (BG:848-851). Unless it is set: 24, the padding at the end of the origin's button, of a
//   child that grows itself (animateWidth; BG:1046-1056; compose material3:
//   Button.kt:923-929), and 0 of one that does not, which so gives its neighbors nothing
//   (BG:920). Set to undefined it is that default again.
// - alignment: Modifier.align (BG:859): Qt.AlignTop, Qt.AlignVCenter or Qt.AlignBottom in
//   the place of the group's verticalAlignment; 0, the default, is the group's.
class ButtonGroupItem : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal weight READ weight WRITE setWeight NOTIFY weightChanged FINAL)
    Q_PROPERTY(bool animateWidth READ animateWidth WRITE setAnimateWidth RESET resetAnimateWidth
               NOTIFY animateWidthChanged FINAL)
    Q_PROPERTY(qreal compressionLimit READ compressionLimit WRITE setCompressionLimit
               RESET resetCompressionLimit NOTIFY compressionLimitChanged FINAL)
    Q_PROPERTY(int alignment READ alignment WRITE setAlignment NOTIFY alignmentChanged FINAL)
    QML_ELEMENT
    QML_UNCREATABLE("ButtonGroupItem is an attached type")
    QML_ATTACHED(Material3::ButtonGroupItem)

public:
    // ButtonDefaults.ContentPadding, its end (BG:1055; Button.kt:923-929;
    // compose material3: tokens/BaselineButtonTokens.kt:135-136)
    static constexpr qreal defaultCompressionLimit = 24.0;

    using QObject::QObject;

    static ButtonGroupItem *qmlAttachedProperties(QObject *object)
    {
        return new ButtonGroupItem(object);
    }

    qreal weight() const { return m_weight; }
    void setWeight(qreal weight);
    bool animateWidth() const;
    void setAnimateWidth(bool animateWidth);
    void resetAnimateWidth();
    std::optional<bool> animateWidthSet() const { return m_animateWidth; }
    qreal compressionLimit() const;
    void setCompressionLimit(qreal compressionLimit);
    void resetCompressionLimit();
    std::optional<qreal> compressionLimitSet() const { return m_compressionLimit; }
    // What follows from the group: told when the group changes its kind
    void defaultsChanged();
    int alignment() const { return m_alignment; }
    void setAlignment(int alignment);

signals:
    void weightChanged();
    void animateWidthChanged();
    void compressionLimitChanged();
    void alignmentChanged();

private:
    ButtonGroupLayout *group() const;
    void tellGroup() const;

    qreal m_weight = 0.0;
    std::optional<bool> m_animateWidth;
    std::optional<qreal> m_compressionLimit;
    int m_alignment = 0;
};

// What MaterialButtonGroup.qml is built on, and nothing an app uses: an item that places its
// children as the origin's ButtonGroup does (buttongroupmeasure.h), lets a pressed child grow
// and, connected, gives its buttons the shapes of a connected group.
//
// - A child is as wide as its implicit width, or as its weight makes it, and keeps its
//   height; the group sets its width, its place and, where it does not fit, whether it is
//   visible. One that an app hides has no place, as with Qt's positioners, nor has one
//   without an implicit width and a weight, which a Repeater is.
// - Whether a child is pressed is its property down, or pressed where it has no down, and
//   whether it is checked its property checked: the buttons of the style and of Qt Quick
//   Controls have them, and so may any item.
// - The pressed animation of a child (ButtonGroupPress) is made with its first press. The
//   spring is the fast spatial one of the motion scheme of the theme around the group
//   (BG:138; Springs::motionScheme()), asked when a way begins, in both levels of the style:
//   the component has no form without it. With Material 3 that is the standard scheme
//   unless an app has set one.
// - connected: the container of each child, its background where that has the four corner
//   radii of a Rectangle, has the shape of its place: the first child that is shown the
//   leading one, the last the trailing one, the others the middle one, a single child the
//   leading one (BG:196-275). Its outer corners are full, its inner ones 8, and 4 while it is
//   pressed; checked, it is full all round (CT:34-36). It goes from one to the next as a
//   toggle button of the origin does (TB:1699-1720; cornershapemotion.h), by the same spring.
//   The shape of another place is there at once, as that of a button the group gets or lets
//   go: the origin's state of the shape is made anew with other shapes (TB:1715). A container
//   that the group lets go has the corners of its own shape again (ButtonContainer.
//   retakeShape()).
// - A change of a child that nobody sees is there at once (motion/itemseen.h).
// - While a spring runs, a step of the clock costs what moves: the children are placed anew
//   only while a pressed animation runs, and corners are written only where they are other
//   than those written last. What a child is asked by name (its properties, its
//   background's corners) is looked up once.
// - overflowItem is the indicator, a child that is not placed with the others: it stands
//   after the last child that is shown and is visible while not all are. Its implicit width
//   is the room it takes, and it is made narrower where less than that is left
//   (BG:711-713). MaterialButtonGroup.qml makes it when overflowing first turns true.
// - moving: whether a child is on its way, for the tests.
class ButtonGroupLayout : public ChildLayout, private MotionClock::Client
{
    Q_OBJECT
    Q_PROPERTY(qreal spacing READ spacing WRITE setSpacing NOTIFY spacingChanged FINAL)
    Q_PROPERTY(qreal expandedRatio READ expandedRatio WRITE setExpandedRatio
               NOTIFY expandedRatioChanged FINAL)
    Q_PROPERTY(bool connected READ isConnected WRITE setConnected NOTIFY connectedChanged FINAL)
    Q_PROPERTY(int verticalAlignment READ verticalAlignment WRITE setVerticalAlignment
               NOTIFY verticalAlignmentChanged FINAL)
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY mirroredChanged FINAL)
    Q_PROPERTY(QQuickItem *overflowItem READ overflowItem WRITE setOverflowItem
               NOTIFY overflowItemChanged FINAL)
    Q_PROPERTY(bool overflowing READ isOverflowing NOTIFY overflowingChanged FINAL)
    Q_PROPERTY(int visibleCount READ visibleCount NOTIFY visibleCountChanged FINAL)
    Q_PROPERTY(QQmlListProperty<QQuickItem> overflowedItems READ overflowedItems
               NOTIFY overflowedItemsChanged FINAL)
    Q_PROPERTY(bool moving READ isMoving NOTIFY movingChanged FINAL)
    QML_ELEMENT

public:
    // ButtonGroupDefaults.ExpandedRatio (BG:186)
    static constexpr qreal defaultExpandedRatio = 0.15;
    // The inner corners of a connected group at rest and pressed: InnerCornerCornerSize and
    // PressedInnerCornerCornerSize (CT:34-35; compose material3: tokens/ShapeTokens.kt:76, 81)
    static constexpr qreal innerCorner = 8.0;
    static constexpr qreal pressedInnerCorner = 4.0;

    // Where a button stands in a connected group
    enum Place { Leading, Middle, Trailing };

    // The shape of a button of a connected group in a state: pressed before checked before
    // the rest (TB:1705-1712), of connectedLeadingButtonShapes, connectedMiddleButtonShapes
    // and connectedTrailingButtonShapes (BG:196-275)
    static CornerShape connectedShape(Place place, bool pressed, bool checked);

    explicit ButtonGroupLayout(QQuickItem *parent = nullptr);
    ~ButtonGroupLayout() override;

    qreal spacing() const { return m_spacing; }
    void setSpacing(qreal spacing);
    qreal expandedRatio() const { return m_expandedRatio; }
    void setExpandedRatio(qreal expandedRatio);
    bool isConnected() const { return m_connected; }
    void setConnected(bool connected);
    int verticalAlignment() const { return m_verticalAlignment; }
    void setVerticalAlignment(int alignment);
    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);
    QQuickItem *overflowItem() const { return m_overflowItem; }
    void setOverflowItem(QQuickItem *item);
    bool isOverflowing() const { return m_overflowing; }
    int visibleCount() const { return m_visibleCount; }
    // The children that do not fit, in their order
    QQmlListProperty<QQuickItem> overflowedItems();
    bool isMoving() const { return m_moving; }

    // What a ButtonGroupItem tells when one of its values changes
    void itemChanged(QQuickItem *child);

signals:
    void spacingChanged();
    void expandedRatioChanged();
    void connectedChanged();
    void verticalAlignmentChanged();
    void mirroredChanged();
    void overflowItemChanged();
    void overflowingChanged();
    void visibleCountChanged();
    void overflowedItemsChanged();
    void movingChanged();

protected:
    void arrange(const QList<QQuickItem *> &children) override;
    bool isHiddenByLayout(const QQuickItem *child) const override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;

private slots:
    void memberChanged();
    void memberBackgroundChanged();

private:
    // What the group knows of a child
    struct Member
    {
        bool down = false;
        bool checked = false;
        // made with the first press
        std::unique_ptr<ButtonGroupPress> press;
        // while the group is connected and the child is shown and has a container
        std::unique_ptr<CornerShapeMotion> shape;
        Place place = Leading;
        QPointer<QQuickItem> container;
        // What is looked up by name once: the properties down (or pressed), checked and
        // background of the child, -1 where it has none, and the four corner radii of the
        // container, top left, top right, bottom right, bottom left
        int pressProperty = -1;
        int checkedProperty = -1;
        int backgroundProperty = -1;
        std::array<QMetaProperty, 4> corners;
        // the radii written last, in that order, so that a shape at rest writes nothing
        std::array<double, 4> written { -1.0, -1.0, -1.0, -1.0 };
        // whether the child's background is to be looked at again
        bool backgroundChanged = true;
        // the arrangement that last gave the child a place
        quint32 placedIn = 0;
    };

    void advance(double milliseconds) override;
    bool isRunning() const override;

    void watch(QQuickItem *child);
    void forget(QQuickItem *child);
    bool animatesWidth(const QQuickItem *child) const;
    SpringDescription spring() const;
    void follow(QQuickItem *child, Member &member, bool moves);
    void shape(QQuickItem *child, Member &member, Place place);
    void letGo(Member &member);
    void draw(Member &member) const;
    void tellMoving();

    qreal m_spacing = 0.0;
    qreal m_expandedRatio = defaultExpandedRatio;
    bool m_connected = false;
    int m_verticalAlignment = Qt::AlignTop;
    bool m_mirrored = false;
    QPointer<QQuickItem> m_overflowItem;
    bool m_overflowing = false;
    int m_visibleCount = 0;
    // the children the group has hidden, in their order
    QList<QQuickItem *> m_overflowed;
    bool m_moving = false;
    quint32 m_arrangement = 0;
    // by the child
    std::unordered_map<QQuickItem *, Member> m_members;
};

} // namespace Material3
