// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): its
// FloatingActionButtonMenu with the column of its items, and what its
// FloatingActionButtonMenuItem moves (commonMain/androidx/compose/material3/
// FloatingActionButtonMenu.kt), with the numbers of its tokens
// (commonMain/androidx/compose/material3/tokens/FabMenuBaselineTokens.kt). Copyright 2024 The
// Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: FM is compose material3: FloatingActionButtonMenu.kt, FT compose
// material3: tokens/FabMenuBaselineTokens.kt.

#pragma once

#include "fabmenustagger.h"

#include "motion/motionclock.h"
#include "spring/springcontroller.h"
#include "wrap/childlayout.h"

#include <QtQml/qqmlregistration.h>
#include <QtCore/QPointer>

#include <optional>
#include <unordered_map>

namespace Material3 {

// What FloatingActionButtonMenu.qml is built on, and nothing an app uses: an item that places
// the items of the menu above its button as the origin's FloatingActionButtonMenu does
// (FM:116-192, 195-308) and lets them come and go one after the other.
//
// - The children but the button are the items, in their order from the top. Each keeps its
//   height; they are 4 apart (FM:266; FT:42-43) and stand at the side horizontalAlignment
//   says: Qt.AlignRight, the default, is the end, Qt.AlignLeft the start, Qt.AlignHCenter the
//   middle (FM:120, 181, 299), the sides turned round in a mirrored layout.
// - button is the button that opens the menu, as a rule a ToggleFloatingActionButton. It is
//   made a child of the menu and its last one, so that the Tab key comes to it after the
//   items, as the origin composes it after them (FM:129-155). It stands 16 above the bottom
//   of the menu (FM:160, 187; :741-742), the items end 8 above it (FM:274-279; FT:24-25),
//   and the whole has 16 at its left and its right (FM:127; :737-738).
// - The menu is as wide as its widest item at the moment or its button, and as high as its
//   button with the 16 below it while no item is placed, as all items with their gaps, the
//   button and the room around it otherwise (FM:168-177, 280, 292). Its implicit size is
//   that. In an item that is larger, the menu stands at the bottom and at the side of
//   horizontalAlignment.
// - expanded: the stagger (fabmenustagger.h) counts to the number of items, by the slow
//   effects spring of the motion scheme, and back to 0; the item i of count is shown while
//   i >= count - shownCount, so the one nearest to the button comes first and goes last
//   (FM:253-261, 283). The origin tells an item so by a ruler at the top of the items that
//   are shown (FM:296, 356), which is the same.
// - An item that is shown goes to its own width by the fast spatial spring and to the opacity
//   1 by the fast effects spring, one that is not to no width and the opacity 0 (FM:342-343,
//   355-370). Its width is its implicit width times the spring's number, never below none
//   (FM:386-387) and beyond it where the spring goes beyond; it is not placed, so not
//   visible, while its opacity is 0 (FM:372-375, 665-711). The springs of an item are made
//   with its first way. A new end on the way keeps the velocity of both: the origin calls
//   animateTo() from a coroutine of the item's scope that nothing cancels (FM:361, 368), and
//   animateTo() reads the velocity before it stops the animation before it (compose animation
//   core 1.12.0: Animatable.kt:230, 299, 324-326). That rests on reasoning about the order of
//   the cancellation, as the same does for the stagger.
// - The springs are those of the motion scheme of the theme around the menu
//   (Springs::motionScheme()), asked when a way begins, in both levels of the style: the
//   component has no form without them.
// - What the menu is made with is there at once (FM:261, 363, 370), and so is an item that
//   comes later, and a change that nobody sees (motion/itemseen.h).
// - While the button has the focus and the menu is expanded, the Tab key without Shift and
//   the Down key give the focus to the first item that is shown, from the top (FM:138-152);
//   the layout filters the button's key events for that.
// - Every child but the button is an item of the menu, also one that is no
//   FloatingActionButtonMenuItem; the origin's menu would never hide such a one. A child
//   without a width of its own or without a height is none and has no place, which a
//   Repeater is, as in Qt's positioners.
// - visible stays the app's: an item that an app hides is no item, and one again when it is
//   shown. So the menu does not hide an item by its visible: an item whose opacity is 0 is
//   kept as the child of an item of the menu that is not visible (held), where nothing sees
//   it, the Tab key does not come to it and assistive technology is told that it is not
//   seen, and it is a child of the menu again when it comes. Its parent is not the menu
//   while it is held. What an app did with the visible of a held item shows when the item
//   is a child of the menu again, so the menu looks once when it expands, before it counts.
// - The menu writes the opacity and the width of an item. One that is given another parent
//   has the opacity 1 and its own width again, when the events are next handled.
// - The origin fades an item as one picture, placed with a layer of its opacity (FM:374). A
//   FloatingActionButtonMenuItem does that itself, with a layer of an item inside it that
//   does not change its size, while its opacity is between none and all
//   (FloatingActionButtonMenuItem.qml); the menu sets no layer on a
//   child, which is the app's to set. So a child that is another item fades as Qt Quick
//   fades: each of its children by itself, one showing through the other.
//   Qt makes what draws a layer a child of the item's parent, beside the item: such a child
//   of the menu is no item and has no place in their order.
// - An item that goes while it has the focus gives the focus to the button, as the Tab key
//   would: Qt leaves the focus on an item that is no longer seen, which Space and Return
//   would then click.
//   One that has only the focus of a focus scope that is not the active one gives that up,
//   so that it does not get the keys when the scope becomes active.
// - A button that is replaced is no longer in the menu: it has no parent item.
// - button is the control that has the focus itself: the keys are filtered on it, and an
//   item around a control never sees its Tab key.
// - Items that are higher than the room the menu is given are not scrolled: they stand from
//   the bottom upwards and beyond the menu's top, where nothing cuts them.
//
// Known deviations from the origin: no number is rounded to whole device pixels, where the
// origin measures in whole pixels (FM:160, 266, 387). A way begins at the change, where the
// origin's begins with the frame after it. An item's width and opacity rest when the spring
// is nearer than a thousandth to its end and slower than that (spring/springcontroller.h),
// where the origin's rest at their estimated duration for the threshold 0.01. The focus
// goes to the button when the item that has it goes, where the origin, by reading, leaves it
// on the node that is no longer placed. Not ported:
// the scrolling of items that are higher than the room the menu is given (FM:203, 227-239,
// 294).
class FabMenuLayout : public ChildLayout, private MotionClock::Client
{
    Q_OBJECT
    Q_PROPERTY(bool expanded READ isExpanded WRITE setExpanded NOTIFY expandedChanged FINAL)
    Q_PROPERTY(QQuickItem *button READ button WRITE setButton NOTIFY buttonChanged FINAL)
    Q_PROPERTY(int horizontalAlignment READ horizontalAlignment WRITE setHorizontalAlignment
               NOTIFY horizontalAlignmentChanged FINAL)
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY mirroredChanged FINAL)
    Q_PROPERTY(int effectiveHorizontalAlignment READ effectiveHorizontalAlignment
               NOTIFY effectiveHorizontalAlignmentChanged FINAL)
    Q_PROPERTY(int count READ count NOTIFY countChanged FINAL)
    Q_PROPERTY(int shownCount READ shownCount NOTIFY shownCountChanged FINAL)
    Q_PROPERTY(bool moving READ isMoving NOTIFY movingChanged FINAL)
    QML_ELEMENT

public:
    // FabMenuPaddingHorizontal (FM:737-738)
    static constexpr qreal paddingHorizontal = 16.0;
    // FabMenuButtonPaddingBottom (FM:741-742)
    static constexpr qreal buttonPaddingBottom = 16.0;
    // FabMenuPaddingBottom, CloseButtonBetweenSpace (FM:739-740; FT:24-25)
    static constexpr qreal paddingBottom = 8.0;
    // FabMenuItemSpacingVertical, ListItemBetweenSpace (FM:747-748; FT:42-43)
    static constexpr qreal itemSpacing = 4.0;

    explicit FabMenuLayout(QQuickItem *parent = nullptr);
    ~FabMenuLayout() override;

    bool isExpanded() const { return m_expanded; }
    void setExpanded(bool expanded);
    QQuickItem *button() const { return m_button; }
    void setButton(QQuickItem *button);
    int horizontalAlignment() const { return m_horizontalAlignment; }
    void setHorizontalAlignment(int alignment);
    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);
    // Qt.AlignLeft, Qt.AlignHCenter or Qt.AlignRight as it is in the scene
    int effectiveHorizontalAlignment() const;
    // How many items there are, and how many of them the stagger shows
    int count() const { return int(m_items.size()); }
    int shownCount() const { return m_stagger.value(); }
    bool isMoving() const { return m_moving; }

    // The item with an index, from the top; null beyond the items
    Q_INVOKABLE QQuickItem *itemAt(int index) const;

signals:
    void expandedChanged();
    void buttonChanged();
    void horizontalAlignmentChanged();
    void mirroredChanged();
    void effectiveHorizontalAlignmentChanged();
    void countChanged();
    void shownCountChanged();
    void movingChanged();

protected:
    void arrange(const QList<QQuickItem *> &children) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    // What the menu knows of an item
    struct Member
    {
        // whether the stagger shows it: the end of its two springs
        bool shown = false;
        // where the two rest while they have no spring
        double width = 0.0;
        double alpha = 0.0;
        // made with the first way
        std::optional<SpringController> widthSpring;
        std::optional<SpringController> alphaSpring;
        // whether the menu keeps it where nothing sees it (see above)
        bool held = false;

        double widthNow() const { return widthSpring ? widthSpring->value() : width; }
        double alphaNow() const { return alphaSpring ? alphaSpring->value() : alpha; }
        bool isRunning() const
        {
            return (widthSpring && widthSpring->isRunning())
                    || (alphaSpring && alphaSpring->isRunning());
        }
    };

    void advance(double milliseconds) override;
    bool isRunning() const override;

    // Whether a change moves: the menu is made, and somebody sees it
    bool moves() const;
    void follow(Member &member, bool shown, bool moves);
    void focusFirstItem();
    void leaveScopedFocus(QQuickItem *item);
    // The order of the items from the children of the moment, the held ones where they were
    void order();
    void hold(QQuickItem *item, Member &member);
    void release(QQuickItem *item, Member &member);
    // What an app did with the visible of the held items, before the menu counts
    void look();

    bool m_expanded = false;
    QPointer<QQuickItem> m_button;
    int m_horizontalAlignment = Qt::AlignRight;
    bool m_mirrored = false;
    bool m_moving = false;
    // whether the stagger has the number it is made with (FM:261)
    bool m_staggerMade = false;
    FabMenuStagger m_stagger;
    // the items as they were placed last, from the top
    QList<QQuickItem *> m_items;
    // every child that may be an item, and the held ones, in their order
    QList<QPointer<QQuickItem>> m_order;
    // what the held items are children of; made with the first one
    QQuickItem *m_holder = nullptr;
    // while the menu moves an item to there or back
    bool m_moves = false;
    // by the item
    std::unordered_map<const QQuickItem *, Member> m_members;
};

} // namespace Material3
