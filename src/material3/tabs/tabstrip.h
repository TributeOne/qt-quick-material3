// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): see tabmotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// With Material 3 Expressive, which the Material library does not have for its TabBar: which
// springs of the motion scheme move the indicator, the colors of the tabs and the view, from
// Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/TabRow.kt and Tab.kt). Copyright 2022 The Android Open
// Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md.
//
// Short references: CTR is compose material3: TabRow.kt, CT compose material3: Tab.kt.

#pragma once

#include "color/colorscheme.h"
#include "ink/inkonneed.h"
#include "tabmotion.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtGui/QColor>
#include <QtCore/QPointF>
#include <QtCore/QPointer>
#include <QtCore/QVariantAnimation>

#include <memory>
#include <utility>

namespace Material3 {

class FlickableScroll;
class TabStrip;

// The content of a TabButton, and nothing an app uses: it lays out the label, the text, the icon
// or the icon above the text (tabs.dart:203-230), says what color it has, and makes what most
// tabs never show when it is first needed: the icon, and the ink (InkOnNeed).
//
// How much of the selected color the label has, and whether a mouse is over the tab, it is told
// by the TabStrip of the bar. A tab in no bar of the style shows its checked state at once, in
// the colors of a primary one, and no hover.
class TabLook : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *tab READ tab WRITE setTab NOTIFY tabChanged FINAL)
    Q_PROPERTY(Material3::TabStrip *strip READ strip WRITE setStrip NOTIFY stripChanged FINAL)
    Q_PROPERTY(QQuickItem *text READ text WRITE setText NOTIFY textChanged FINAL)
    Q_PROPERTY(QString iconName READ iconName WRITE setIconName NOTIFY iconNameChanged FINAL)
    Q_PROPERTY(bool checked READ isChecked WRITE setChecked NOTIFY checkedChanged FINAL)
    Q_PROPERTY(Material3::ColorScheme colorScheme READ colorScheme WRITE setColorScheme
               NOTIFY colorSchemeChanged FINAL)
    Q_PROPERTY(bool checkable READ isCheckable WRITE setCheckable NOTIFY checkableChanged FINAL)
    Q_PROPERTY(QColor color READ color NOTIFY colorChanged FINAL)
    Q_PROPERTY(QQuickItem *labelItem READ labelItem NOTIFY partsChanged FINAL)
    Q_PROPERTY(QQuickItem *iconItem READ iconItem NOTIFY partsChanged FINAL)
    QML_ELEMENT

public:
    explicit TabLook(QQuickItem *parent = nullptr);
    ~TabLook() override;

    QQuickItem *tab() const { return m_tab; }
    void setTab(QQuickItem *tab);
    TabStrip *strip() const { return m_strip; }
    void setStrip(TabStrip *strip);
    // The line of the text, a Text; empty it is no part of the label
    QQuickItem *text() const { return m_text; }
    void setText(QQuickItem *text);
    QString iconName() const { return m_iconName; }
    void setIconName(const QString &name);
    bool isChecked() const { return m_checked; }
    void setChecked(bool checked);
    ColorScheme colorScheme() const { return m_colors; }
    void setColorScheme(const ColorScheme &colors);
    // Whether assistive technology is told that the chosen tab is checked: on every platform but
    // iOS (TabButton.qml). Tests set it.
    bool isCheckable() const { return m_checkable; }
    void setCheckable(bool checkable);

    // What the label is drawn in (_TabStyle, :307-312)
    QColor color() const { return m_color; }
    // The parts of the label, null where there is none
    QQuickItem *labelItem() const { return hasText() ? m_text.data() : nullptr; }
    QQuickItem *iconItem() const { return hasIcon() ? m_icon.data() : nullptr; }

    // From the strip
    void setShare(double share); // TabMotion::selectedShare()
    double share() const { return m_share; }
    InkOnNeed *ink() { return &m_ink; }
    void barChanged();
    // The label's box in the tab (the KeyedSubtree, :2083)
    TabSpan label() const;

signals:
    void tabChanged();
    void stripChanged();
    void textChanged();
    void iconNameChanged();
    void checkedChanged();
    void colorSchemeChanged();
    void checkableChanged();
    void colorChanged();
    void partsChanged();

protected:
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

private slots:
    void layOut();
    void giveWidth();

private:
    bool hasText() const;
    bool hasIcon() const { return !m_iconName.isEmpty(); }
    QColor selectedColor() const;
    qreal labelWidth() const;
    void updateColor();
    void updateInkColors();
    bool scrolls() const;

    QPointer<QQuickItem> m_tab;
    QPointer<TabStrip> m_strip;
    QPointer<QQuickItem> m_text;
    QPointer<QQuickItem> m_icon;
    InkOnNeed m_ink { this };
    QString m_iconName;
    ColorScheme m_colors;
    bool m_checked = false;
    bool m_checkable;
    QColor m_color;
    double m_share = 0.0;
    // Which parts there are, as last told
    int m_parts = 0;
    // Whether the tab has its width from here
    bool m_ownWidth = false;
};

// What a TabBar shows of the way between its tabs, and nothing an app uses: TabBar.qml gives
// it the bar and the view and draws the indicator it says. It may change with
// TabBar.qml at any time.
//
// It holds the source's TabController, a TabPosition. Only one function shows a new one
// (show()), from nothing but the position and the places of the tabs: what moves the value by
// itself, the clock today, has no part in what is drawn.
//
// The clock is an animation of the program like that of FlickableScroll, one for the whole bar,
// made when the first index begins its way.
//
// Tabs are found anew, and a new index begins its way, when the items are polished, just
// before the next frame: TabBar of Qt's templates gives a new index before it takes a tab out
// (Qt 6.11.3: qquickcontainer.cpp, removeItem()), so that only then it is clear why the
// index changed. When the tabs are others than before, the bar comes to rest at the index at
// once: the source gives its controller the new number of tabs without a way to another index
// (tab_controller.dart:162-183, 507-527). So it does when it is made, also with an
// index of Component.onCompleted.
//
// Material 3 Expressive (docs/decisions/0032). The source's TabBar has no form of that level.
// Compose's row moves its indicator's offset and its width, each on its own, to those of the
// chosen tab by the default spatial spring of the motion scheme (CTR:405-406, 524-527,
// 680-749), scrolls to the tab by that spring (CTR:525, 1140-1160), and moves the color of a
// tab that becomes the chosen one by the default effects spring and that of a tab that was
// by the fast one (CT:269-292). Here, when the theme around the bar has that level at the
// moment a tab is chosen (Springs::expressiveScheme()), with the numbers of Springs for
// Theme.motionScheme:
// - the indicator's left end and its width go by the spring from what is shown to where it
//   rests below the chosen tab, the source's rest (label or tab). It replaces the 300 ms along
//   Curves.ease and the source's way between, linear or elastic. Nothing keeps it between
//   the two tabs: the expressive spring takes it beyond its rest. A width is none below 0.
// - each tab's share of the selected color goes by a spring of its own from what is shown to
//   1 or 0, kept between them, where the source's two tabs share one number.
// - the view of a bar that scrolls goes to the source's place for the tab by the spring and
//   stays between its ends (FlickableScroll).
// - a tab that is chosen on the way bends each motion: a spring goes on with the velocity it
//   has. A rest that moves on the way, because a tab changes its width, is followed in the
//   same way (CTR:707-709, 723-725).
// - the source's controller runs as with Material 3: the pages of a TabBarView follow it,
//   in their 300 ms, since Compose's row has no pages. While pages under a finger lead the
//   bar, it shows the source's indicator and colors for their place; springs that are still
//   on their way then go there from where they are.
// - when the springs and the controller rest, the springs are gone: at rest the bar is that
//   of Material 3. With Material 3 none is made. A theme that goes back to Material 3 while
//   they are on their way leaves them the bar until then: a way that began with springs ends
//   with them.
class TabStrip : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *bar READ bar WRITE setBar NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QQuickItem *view READ view WRITE setView NOTIFY inputsChanged FINAL)
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY inputsChanged
               FINAL)
    Q_PROPERTY(bool secondary READ isSecondary WRITE setSecondary NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool scrollable READ isScrollable WRITE setScrollable NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool mirrored READ isMirrored WRITE setMirrored NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QPointF mouse READ mouse WRITE setMouse NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool animating READ isAnimating NOTIFY animatingChanged FINAL)
    Q_PROPERTY(bool indicatorShown READ isIndicatorShown NOTIFY indicatorChanged FINAL)
    Q_PROPERTY(qreal indicatorX READ indicatorX NOTIFY indicatorChanged FINAL)
    Q_PROPERTY(qreal indicatorWidth READ indicatorWidth NOTIFY indicatorChanged FINAL)
    QML_ELEMENT

public:
    explicit TabStrip(QQuickItem *parent = nullptr);
    ~TabStrip() override;

    QQuickItem *bar() const { return m_bar; }
    void setBar(QQuickItem *bar);
    // The Flickable the tabs are in
    QQuickItem *view() const { return m_view; }
    void setView(QQuickItem *view);
    int currentIndex() const { return m_currentIndex; }
    void setCurrentIndex(int index);
    bool isSecondary() const { return m_secondary; }
    void setSecondary(bool secondary);
    bool isScrollable() const { return m_scrollable; }
    void setScrollable(bool scrollable);
    bool isMirrored() const { return m_mirrored; }
    void setMirrored(bool mirrored);
    // Where a mouse is, in the bar's coordinates; outside of the bar there is none
    QPointF mouse() const { return m_mouse; }
    void setMouse(const QPointF &point);

    bool isAnimating() const { return m_position.indexIsChanging; }
    bool isIndicatorShown() const { return m_indicatorShown; }
    // The indicator, in the coordinates of what the view scrolls
    qreal indicatorX() const { return m_indicator.left; }
    qreal indicatorWidth() const { return m_indicator.width(); }

    // The focus of the tab beside this one in the bar, to the left (-1) or to the right (1),
    // as the arrow keys give it in the source: DirectionalFocusIntent (flutter 3.47.9:
    // widgets/app.dart:1277-1282, 1356-1361). Returns whether there is one; beyond the bar the
    // arrow keys of the source go on to what lies there, which an app does here.
    Q_INVOKABLE bool focusBeside(QQuickItem *tab, int step);
    // Scrolls a tab that the keyboard gave the focus into view, at once
    // (flutter 3.47.9: widgets/focus_traversal.dart:205-220)
    Q_INVOKABLE void reveal(QQuickItem *tab);

    // For the pages of a TabBarView (tabpages.h), which move with the bar.
    //
    // The bar leads while it runs to a new index: position() tells from where and to which tab,
    // way() how much of it is done, 0 to 1 along the curve.
    const TabPosition &position() const { return m_position; }
    double way() const { return m_way; }
    // The pages lead, under a finger or coming to rest: the bar shows the place they have, and
    // ends a way of its own there. The index is another one when it is more than 1 away
    // (_handleScrollNotification(), tabs.dart:2571-2577).
    void follow(double value);
    // The pages rest: the index is that of the nearest one (tabs.dart:2578-2584)
    void rest(double value);
    // Whether the bar knows its tabs and its index, which its first polish finds
    bool isSettled() const { return !m_tabs.isEmpty() || m_position.index < 0; }
    // Whether the bar has got an index whose way has not begun yet, until the next polish
    bool hasNewIndex() const
    {
        return m_currentIndex != m_position.index && m_currentIndex < m_tabs.size();
    }

    // Whether springs move the indicator, the colors and the view (Material 3 Expressive,
    // see above); for tests
    bool usesSprings() const { return m_springs != nullptr; }

    void addLook(TabLook *look);
    void removeLook(TabLook *look);

signals:
    void inputsChanged();
    void animatingChanged();
    void indicatorChanged();
    // A new index begins its way; the bar is still where it was
    void wayBegan();
    // The bar has moved by itself: on its way, or to an index at once
    void positionMoved();

protected:
    void updatePolish() override;

private slots:
    void layOut();
    void hover();

private:
    QList<QPointer<QQuickItem>> tabsOfBar() const;
    TabLook *lookOf(const QQuickItem *tab) const;
    void watch(const QList<QPointer<QQuickItem>> &tabs);
    void measure();
    void run(int index);
    void settle(int index);
    void lead(int index, double value);
    int keepChosen(const QList<QPointer<QQuickItem>> &before, int index);
    void move(double milliseconds);
    void show();
    FlickableScroll *scroll();
    std::pair<qreal, qreal> ends() const;
    qreal place() const;
    void changeInput();

    QPointer<QQuickItem> m_bar;
    QPointer<QQuickItem> m_view;
    int m_currentIndex = -1;
    bool m_secondary = false;
    bool m_scrollable = false;
    bool m_mirrored = false;

    QPointF m_mouse { -1.0, -1.0 };

    // Null until the first way, its value the milliseconds since the way began
    std::unique_ptr<QVariantAnimation> m_clock;
    // The value the way began at
    double m_from = 0.0;
    double m_way = 1.0;
    TabPosition m_position;

    QList<TabLook *> m_looks;
    QList<QPointer<QQuickItem>> m_tabs;
    QList<QMetaObject::Connection> m_tabConnections;
    // Of each tab: the tab, and where the indicator rests below it
    QList<TabSpan> m_spans;
    QList<TabSpan> m_rests;

    bool m_indicatorShown = false;
    TabSpan m_indicator;

    // The bar has been shown with tabs and a size, and a new index has a way
    bool m_ready = false;
    // The view has to be put at the chosen tab, until its layout is done
    bool m_placeDue = true;
    bool m_layoutEnds = false;
    std::unique_ptr<FlickableScroll> m_scroll;

    // The springs of Material 3 Expressive (see above), made when a tab is chosen under that
    // level and gone when the bar rests
    struct StripSprings;
    void springTo();
    void aimSprings();
    void advanceSprings(double milliseconds);
    void dropSpringsAtRest();
    std::unique_ptr<StripSprings> m_springs;
};

} // namespace Material3
