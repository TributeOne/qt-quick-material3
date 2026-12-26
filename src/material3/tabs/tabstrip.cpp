// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): see tabmotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: which springs move the indicator, the colors of the tabs and
// the view, from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/TabRow.kt and Tab.kt), see tabstrip.h. Copyright 2022
// The Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: as in tabstrip.h.

#include "tabstrip.h"

#include "color/colormath.h"
#include "ink/moduleitem_p.h"
#include "reveal/flickablescroll_p.h"
#include "reveal/reveal.h"
#include "motion/motionclock.h"
#include "spring/springcontroller.h"
#include "spring/springs.h"

#include <QtCore/QOperatingSystemVersion>

#include <algorithm>
#include <vector>

namespace Material3 {

// The label (:33, 203-230, 351; generated/tabs_defaults_m3.g.dart:86)
static constexpr qreal iconSize = 24.0;
static constexpr qreal iconMargin = 2.0;
static constexpr qreal tabHeight = 46.0;
static constexpr qreal textAndIconTabHeight = 72.0;

TabLook::TabLook(QQuickItem *parent)
    : QQuickItem(parent),
      m_checkable(QOperatingSystemVersion::currentType() != QOperatingSystemVersion::IOS)
{
}

TabLook::~TabLook()
{
    if (m_strip)
        m_strip->removeLook(this);
}

void TabLook::setTab(QQuickItem *tab)
{
    if (m_tab == tab)
        return;
    if (m_tab)
        disconnect(m_tab, nullptr, this, nullptr);
    m_tab = tab;
    m_ink.setControl(tab);
    if (tab)
        connect(tab, &QQuickItem::implicitWidthChanged, this, &TabLook::giveWidth);
    giveWidth();
    if (m_strip)
        m_strip->polish();
    emit tabChanged();
}

void TabLook::setStrip(TabStrip *strip)
{
    if (m_strip == strip)
        return;
    if (m_strip)
        m_strip->removeLook(this);
    m_strip = strip;
    if (strip) {
        strip->addLook(this);
    } else {
        m_share = m_checked ? 1.0 : 0.0;
        m_ink.setHovered(false);
    }
    barChanged();
    emit stripChanged();
}

void TabLook::barChanged()
{
    updateColor();
    updateInkColors();
    giveWidth();
}

void TabLook::setText(QQuickItem *text)
{
    if (m_text == text)
        return;
    if (m_text)
        disconnect(m_text, nullptr, this, nullptr);
    m_text = text;
    if (text) {
        // the width of the line, and the height TabButton.qml gives it
        connect(text, &QQuickItem::implicitWidthChanged, this, &TabLook::layOut);
        connect(text, &QQuickItem::heightChanged, this, &TabLook::layOut);
        // the width can stay when the text becomes empty or is no more
        connect(text, SIGNAL(textChanged(QString)), this, SLOT(layOut()));
    }
    layOut();
    emit textChanged();
}

bool TabLook::hasText() const
{
    return m_text && !m_text->property("text").toString().isEmpty();
}

void TabLook::setIconName(const QString &name)
{
    if (m_iconName == name)
        return;
    m_iconName = name;
    if (hasIcon() && !m_icon) {
        m_icon = createModuleItem("Icon", this,
                                  { { QStringLiteral("name"), name },
                                    { QStringLiteral("size"), iconSize },
                                    { QStringLiteral("color"), m_color } });
        if (m_icon)
            m_icon->setParentItem(this);
    } else if (m_icon) {
        m_icon->setProperty("name", name);
    }
    layOut();
    emit iconNameChanged();
}

void TabLook::setChecked(bool checked)
{
    if (m_checked == checked)
        return;
    m_checked = checked;
    if (!m_strip)
        setShare(checked ? 1.0 : 0.0);
    updateInkColors();
    emit checkedChanged();
}

void TabLook::setColorScheme(const ColorScheme &colors)
{
    if (m_colors == colors)
        return;
    m_colors = colors;
    updateColor();
    updateInkColors();
    emit colorSchemeChanged();
}

void TabLook::setCheckable(bool checkable)
{
    if (m_checkable == checkable)
        return;
    m_checkable = checkable;
    emit checkableChanged();
}

bool TabLook::scrolls() const
{
    return m_strip && m_strip->isScrollable();
}

// In a bar that scrolls every tab has its own width (:2203-2205), else the bar gives it one. Not
// a binding of TabButton.qml: the bar's setWidth() would end it.
void TabLook::giveWidth()
{
    if (!m_tab || (!scrolls() && !m_ownWidth))
        return;
    m_ownWidth = scrolls();
    if (m_ownWidth)
        m_tab->setWidth(m_tab->implicitWidth());
    else
        m_tab->resetWidth();
}

// labelColor (generated/tabs_defaults_m3.g.dart:31, 110)
QColor TabLook::selectedColor() const
{
    return m_strip && m_strip->isSecondary() ? m_colors.onSurface() : m_colors.primary();
}

// overlayColor (generated/tabs_defaults_m3.g.dart:43-68, 122-147): that of the chosen label;
// while not chosen onSurface, but for the press in a primary bar
void TabLook::updateInkColors()
{
    m_ink.setColors(m_checked ? selectedColor() : m_colors.onSurface(), selectedColor());
}

void TabLook::setShare(double share)
{
    if (m_share == share)
        return;
    m_share = share;
    updateColor();
}

void TabLook::updateColor()
{
    // unselectedLabelColor (generated/tabs_defaults_m3.g.dart:37, 116)
    const QColor color = mixColors(m_colors.onSurfaceVariant(), selectedColor(), m_share);
    if (m_color == color)
        return;
    m_color = color;
    if (m_icon)
        m_icon->setProperty("color", color);
    emit colorChanged();
}

qreal TabLook::labelWidth() const
{
    const qreal text = hasText() ? std::min(m_text->implicitWidth(), width()) : 0.0;
    return std::max(text, hasIcon() ? iconSize : 0.0);
}

TabSpan TabLook::label() const
{
    const qreal left = x() + (width() - labelWidth()) / 2.0;
    return { left, left + labelWidth() };
}

void TabLook::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    layOut();
}

// Both in the middle, the icon above the text (:218-230)
void TabLook::layOut()
{
    const bool text = hasText();
    const bool icon = hasIcon();
    setImplicitSize(std::max(text ? m_text->implicitWidth() : 0.0, icon ? iconSize : 0.0),
                    text && icon ? textAndIconTabHeight : tabHeight);
    const qreal line = text ? m_text->height() : 0.0;
    const qreal high = line + (icon ? iconSize : 0.0) + (text && icon ? iconMargin : 0.0);
    const qreal top = (height() - high) / 2.0;
    if (m_icon) {
        m_icon->setVisible(icon);
        m_icon->setPosition({ (width() - iconSize) / 2.0, top });
    }
    if (text) {
        const qreal wide = std::min(m_text->implicitWidth(), width());
        m_text->setWidth(wide);
        m_text->setPosition({ (width() - wide) / 2.0, top + high - line });
    }
    if (m_strip)
        m_strip->polish();
    const int parts = (text ? 1 : 0) + (icon ? 2 : 0);
    if (m_parts != parts) {
        m_parts = parts;
        emit partsChanged();
    }
}

// The numbers of Compose's indicator and of its tabs (CTR:680-749, CT:269-292), on the clock
// of the small motions
struct TabStrip::StripSprings final : private MotionClock::Client
{
    StripSprings(TabStrip *strip, const TabSpan &shown)
        : strip(strip)
        , left(SpringDescription(), shown.left)
        , width(SpringDescription(), shown.width())
    {
        left.snapToEnd = true;
        width.snapToEnd = true;
    }

    // How much of the selected color a tab has
    struct Share
    {
        QPointer<TabLook> look;
        SpringController spring;
    };

    void run() { MotionClock::run(this); }
    Share *shareOf(const TabLook *look)
    {
        for (Share &share : shares) {
            if (share.look == look)
                return &share;
        }
        return nullptr;
    }
    bool moves() const
    {
        if (left.isRunning() || width.isRunning())
            return true;
        return std::any_of(shares.cbegin(), shares.cend(),
                           [](const Share &share) { return share.spring.isRunning(); });
    }

    TabStrip *strip;
    // Theme.motionScheme when the last way began
    Theme::MotionScheme scheme = Theme::ExpressiveMotion;
    SpringController left;
    SpringController width;
    std::vector<Share> shares;

private:
    void advance(double milliseconds) override { strip->advanceSprings(milliseconds); }
    bool isRunning() const override { return moves(); }
};

TabStrip::TabStrip(QQuickItem *parent) : QQuickItem(parent) { }

TabStrip::~TabStrip() = default;

// polish() is no slot, and the signals of Qt's templates are connected by name
void TabStrip::layOut()
{
    polish();
}

void TabStrip::changeInput()
{
    polish();
    emit inputsChanged();
}

void TabStrip::setBar(QQuickItem *bar)
{
    if (m_bar == bar)
        return;
    if (m_bar)
        disconnect(m_bar, nullptr, this, nullptr);
    m_bar = bar;
    if (bar) {
        // by name: the class of Qt's templates is private
        connect(bar, SIGNAL(contentChildrenChanged()), this, SLOT(layOut()));
    }
    changeInput();
}

void TabStrip::setView(QQuickItem *view)
{
    if (m_view == view)
        return;
    if (m_view)
        disconnect(m_view, nullptr, this, nullptr);
    m_scroll.reset();
    m_view = view;
    if (view) {
        connect(view, &QQuickItem::widthChanged, this, &QQuickItem::polish);
        connect(view, &QQuickItem::heightChanged, this, &QQuickItem::polish);
        for (const char *signal : { SIGNAL(contentWidthChanged()), SIGNAL(originXChanged()),
                                    SIGNAL(leftMarginChanged()), SIGNAL(rightMarginChanged()) })
            connect(view, signal, this, SLOT(layOut()));
        connect(view, SIGNAL(contentXChanged()), this, SLOT(hover()));
    }
    changeInput();
}

void TabStrip::setCurrentIndex(int index)
{
    if (m_currentIndex == index)
        return;
    m_currentIndex = index;
    changeInput();
}

void TabStrip::setSecondary(bool secondary)
{
    if (m_secondary == secondary)
        return;
    m_secondary = secondary;
    for (TabLook *look : std::as_const(m_looks))
        look->barChanged();
    changeInput();
}

void TabStrip::setScrollable(bool scrollable)
{
    if (m_scrollable == scrollable)
        return;
    m_scrollable = scrollable;
    for (TabLook *look : std::as_const(m_looks))
        look->barChanged();
    // the bar shares its width out anew, also where no tab has changed its own yet
    if (m_bar)
        m_bar->polish();
    if (m_scroll)
        m_scroll->stop();
    m_placeDue = true;
    changeInput();
}

void TabStrip::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    if (m_scroll)
        m_scroll->stop();
    m_placeDue = true;
    changeInput();
}

void TabStrip::setMouse(const QPointF &point)
{
    if (m_mouse == point)
        return;
    m_mouse = point;
    hover();
    emit inputsChanged();
}

// Which tab the mouse is over, also when the tabs move below it. One sensor for the bar: a
// HoverSensor in every tab would be three objects more in each.
void TabStrip::hover()
{
    const bool inside = m_bar && m_bar->contains(m_mouse);
    const QPointF at = inside ? mapFromItem(m_bar, m_mouse) : QPointF();
    for (TabLook *look : std::as_const(m_looks)) {
        const QQuickItem *tab = look->tab();
        look->ink()->setHovered(inside && tab && tab->isEnabled() && tab->isVisible()
                         && QRectF(tab->position(), tab->size()).contains(at));
    }
}

void TabStrip::move(double milliseconds)
{
    m_position.value = TabMotion::valueAt(m_from, m_position.index, milliseconds);
    m_way = TabMotion::valueAt(0.0, 1.0, milliseconds);
    const bool arrived = milliseconds >= TabMotion::duration;
    m_position.indexIsChanging = !arrived;
    show();
    emit positionMoved();
    if (arrived) {
        emit animatingChanged();
        dropSpringsAtRest();
    }
}

void TabStrip::addLook(TabLook *look)
{
    m_looks.append(look);
    polish();
}

void TabStrip::removeLook(TabLook *look)
{
    m_looks.removeOne(look);
    polish();
}

TabLook *TabStrip::lookOf(const QQuickItem *tab) const
{
    for (TabLook *look : m_looks) {
        if (look->tab() == tab)
            return look;
    }
    return nullptr;
}

QList<QPointer<QQuickItem>> TabStrip::tabsOfBar() const
{
    QList<QPointer<QQuickItem>> tabs;
    if (!m_bar)
        return tabs;
    const int count = m_bar->property("count").toInt();
    for (int i = 0; i < count; ++i) {
        QQuickItem *tab = nullptr;
        QMetaObject::invokeMethod(m_bar, "itemAt", Q_RETURN_ARG(QQuickItem *, tab),
                                  Q_ARG(int, i));
        if (tab)
            tabs.append(tab);
    }
    return tabs;
}

void TabStrip::watch(const QList<QPointer<QQuickItem>> &tabs)
{
    for (const QMetaObject::Connection &connection : std::as_const(m_tabConnections))
        disconnect(connection);
    m_tabConnections.clear();
    for (QQuickItem *tab : tabs) {
        m_tabConnections << connect(tab, &QQuickItem::xChanged, this, &QQuickItem::polish)
                         << connect(tab, &QQuickItem::widthChanged, this, &QQuickItem::polish)
                         << connect(tab, &QQuickItem::enabledChanged, this, &TabStrip::hover)
                         << connect(tab, &QQuickItem::visibleChanged, this, &TabStrip::hover);
    }
    m_tabs = tabs;
}

void TabStrip::measure()
{
    m_spans.clear();
    m_rests.clear();
    const qreal height = m_view ? m_view->height() : 0.0;
    const qreal tabHeight = m_bar ? m_bar->property("contentHeight").toReal() : 0.0;
    for (const QPointer<QQuickItem> &tab : std::as_const(m_tabs)) {
        const TabSpan span { tab->x(), tab->x() + tab->width() };
        TabSpan rest = span;
        if (!m_secondary) {
            const TabLook *look = lookOf(tab);
            const TabSpan label = look ? look->label() : TabSpan { 0.0, tab->width() };
            rest = TabMotion::labelIndicator({ span.left + label.left,
                                               span.left + label.right });
        }
        m_spans.append(span);
        m_rests.append(rest);
        // In a bar higher than its tabs they are in its middle, and the indicator at its
        // bottom (CrossAxisAlignment.center, :411). A tab with a height of its own is placed by
        // Qt's bar.
        if (tab->height() == tabHeight)
            tab->setY(std::max(0.0, (height - tabHeight) / 2.0));
    }
}

void TabStrip::updatePolish()
{
    const QList<QPointer<QQuickItem>> tabs = tabsOfBar();
    const bool others = tabs != m_tabs;
    int index = m_currentIndex < tabs.size() ? m_currentIndex : -1;
    const QPointer<QQuickItem> chosen = m_tabs.value(m_position.index);
    if (others) {
        const QList<QPointer<QQuickItem>> before = std::exchange(m_tabs, tabs);
        index = keepChosen(before, index);
        watch(tabs);
        // The view stays where it is, unless the chosen tab is another one
        m_placeDue = m_placeDue || chosen != m_tabs.value(index);
    }
    measure();
    if (others || !m_ready || index < 0 || m_position.index < 0)
        settle(index);
    else if (index != m_position.index)
        run(index);
    if (m_placeDue && index >= 0 && m_scrollable && m_view && m_view->width() > 0)
        scroll()->scrollTo(place(), false);
    show();
    hover();

    // The layout of the bar and of the view takes several polishes; they are all done before
    // the next event
    if (!m_layoutEnds && (m_placeDue || !m_ready) && !m_tabs.isEmpty() && m_view
        && m_view->width() > 0) {
        m_layoutEnds = true;
        QMetaObject::invokeMethod(
                this,
                [this] {
                    m_layoutEnds = false;
                    m_ready = true;
                    m_placeDue = false;
                },
                Qt::QueuedConnection);
    }
}

// TabController.animateTo() (tab_controller.dart:208-236, 272-274): the value runs from where
// it is, also when it is between two tabs, and the tab before is the one chosen last
void TabStrip::run(int index)
{
    const bool animating = m_position.indexIsChanging;
    m_position.previousIndex = m_position.index;
    m_position.index = index;
    m_position.indexIsChanging = true;
    m_from = m_position.value;
    m_way = 0.0;
    // before the clock shows the new way's first picture: the springs begin with what is
    // shown now
    springTo();
    if (!m_clock) {
        m_clock = std::make_unique<QVariantAnimation>();
        m_clock->setStartValue(0.0);
        m_clock->setEndValue(TabMotion::duration);
        m_clock->setDuration(int(TabMotion::duration));
        connect(m_clock.get(), &QVariantAnimation::valueChanged, this,
                [this](const QVariant &value) {
                    // the value is also told when the animation is set up or rewound
                    if (m_clock->state() == QAbstractAnimation::Running)
                        move(value.toDouble());
                });
    }
    m_clock->stop();
    m_clock->start();
    if (!animating)
        emit animatingChanged();
    emit wayBegan();
    // _scrollToCurrentIndex() (:1924-1928); with Material 3 Expressive by the spring of the
    // indicator (CTR:525, 1150-1158)
    const bool scrolls = m_scrollable && m_view
            && (m_springs ? scroll()->scrollTo(place(), Springs::spring(m_springs->scheme,
                                                                        Springs::DefaultSpatial))
                          : scroll()->scrollTo(place(), true));
    if (scrolls)
        scroll()->takeOver();
}

// Asks the level of the theme when a way begins: with Material 3 Expressive the springs are
// there, made from what is shown, and go to the chosen tab; with Material 3 there is none
void TabStrip::springTo()
{
    const auto scheme = Springs::expressiveScheme(this);
    if (!scheme) {
        // A way that began with springs ends with them, under the scheme it began with:
        // they are there only while one of them or the controller is on its way, and the
        // level of Material 3 takes the bar at rest
        if (m_springs)
            aimSprings();
        return;
    }
    if (!m_springs)
        m_springs = std::make_unique<StripSprings>(this, m_indicator);
    m_springs->scheme = *scheme;
    aimSprings();
}

// Each spring goes to where the bar has its end now, from where it is and with the velocity
// it has: the indicator to its rest below the chosen tab (CTR:698-730), a tab's color in by
// the default effects spring and out by the fast one (CT:274-290). While the pages lead, the
// ends are where the source has the indicator and the colors for their place.
void TabStrip::aimSprings()
{
    StripSprings &springs = *m_springs;
    if (m_position.index < 0 || m_position.index >= m_rests.size())
        return;
    const bool runs = m_position.indexIsChanging;
    const TabSpan rest = runs ? m_rests.at(m_position.index)
            : m_secondary ? TabMotion::linearIndicator(m_rests, m_position)
                          : TabMotion::elasticIndicator(m_rests, m_position, m_mirrored);
    const SpringDescription spatial = Springs::spring(springs.scheme, Springs::DefaultSpatial);
    if (springs.left.target() != rest.left) {
        springs.left.spring = spatial; // CTR:406, 527
        springs.left.animateTo(rest.left);
    }
    if (springs.width.target() != rest.width()) {
        springs.width.spring = spatial;
        springs.width.animateTo(rest.width());
    }
    for (int i = 0; i < m_tabs.size(); ++i) {
        TabLook *look = lookOf(m_tabs.at(i));
        if (!look)
            continue;
        const double end = runs ? (i == m_position.index ? 1.0 : 0.0)
                : std::clamp(TabMotion::selectedShare(i, m_position), 0.0, 1.0);
        StripSprings::Share *share = springs.shareOf(look);
        if (!share) {
            const double shown = std::clamp(look->share(), 0.0, 1.0);
            if (shown == end)
                continue;
            springs.shares.push_back({ look, SpringController(SpringDescription(), shown) });
            share = &springs.shares.back();
            share->spring.snapToEnd = true;
        } else if (share->spring.target() == end) {
            continue;
        }
        share->spring.spring = Springs::spring(
                springs.scheme, end > share->spring.value() ? Springs::DefaultEffects
                                                            : Springs::FastEffects);
        share->spring.animateTo(end);
    }
    if (springs.moves())
        springs.run();
}

void TabStrip::advanceSprings(double milliseconds)
{
    StripSprings &springs = *m_springs;
    springs.left.advance(milliseconds);
    springs.width.advance(milliseconds);
    for (StripSprings::Share &share : springs.shares)
        share.spring.advance(milliseconds);
    show();
    dropSpringsAtRest();
}

// At rest the bar is that of the other level: what it shows is where the springs ended
void TabStrip::dropSpringsAtRest()
{
    if (!m_springs || m_springs->moves() || m_position.indexIsChanging)
        return;
    m_springs.reset();
    show();
}

// The chosen tab stays the chosen one when another joins before it: the index goes with it. And
// the tab that takes the index of one that has left is checked. With the bars of Qt's styles the
// ListView does both by its own current index, which is not used here (TabBar.qml).
int TabStrip::keepChosen(const QList<QPointer<QQuickItem>> &before, int index)
{
    const QPointer<QQuickItem> chosen = before.value(m_position.index);
    // not where the app chose another one, or the bar has corrected the index
    if (chosen && index == m_position.index) {
        const int now = int(m_tabs.indexOf(chosen));
        if (now >= 0 && now != index) {
            index = now;
            m_bar->setProperty("currentIndex", now);
        }
    }
    if (QQuickItem *tab = m_tabs.value(index); tab && !tab->property("checked").toBool())
        tab->setProperty("checked", true);
    return index;
}

void TabStrip::settle(int index)
{
    const bool animating = m_position.indexIsChanging;
    if (m_clock)
        m_clock->stop();
    m_springs.reset();
    m_position = { double(index), index, index, false };
    if (animating)
        emit animatingChanged();
    emit positionMoved();
}

void TabStrip::follow(double value)
{
    if (m_tabs.isEmpty() || m_position.index < 0)
        return;
    int index = m_position.index;
    if (std::abs(value - index) > 1.0)
        index = std::clamp(qRound(value), 0, int(m_tabs.size()) - 1);
    // what is left when there are more pages than tabs
    lead(index, std::clamp(value, index - 1.0, index + 1.0));
}

void TabStrip::rest(double value)
{
    if (m_tabs.isEmpty() || m_position.index < 0)
        return;
    const int index = std::clamp(qRound(value), 0, int(m_tabs.size()) - 1);
    lead(index, index);
}

// The setters index and offset of the source's controller (tab_controller.dart:208-236, 285-292)
void TabStrip::lead(int index, double value)
{
    const bool animating = m_position.indexIsChanging;
    if (m_clock)
        m_clock->stop();
    if (index == m_position.index && value == m_position.value && !animating)
        return;
    if (index != m_position.index)
        m_position.previousIndex = m_position.index;
    m_position.index = index;
    m_position.value = value;
    m_position.indexIsChanging = false;
    if (m_currentIndex != index) {
        // known here before the bar tells it, so that it begins no way
        m_currentIndex = index;
        m_bar->setProperty("currentIndex", index);
    }
    show();
    // _scrollToControllerValue() (:1930-1956)
    if (m_scrollable && m_view)
        scroll()->scrollTo(place(), false);
    if (animating)
        emit animatingChanged();
}

// All that is drawn, from the position and the places of the tabs
void TabStrip::show()
{
    const bool shown = m_position.index >= 0 && m_position.index < m_rests.size();
    TabSpan indicator;
    if (shown) {
        indicator = m_secondary
                ? TabMotion::linearIndicator(m_rests, m_position)
                : TabMotion::elasticIndicator(m_rests, m_position, m_mirrored);
    }
    if (m_springs && shown) {
        // Material 3 Expressive: where the springs are, whose ends follow the bar. The width
        // is none below 0.
        aimSprings();
        StripSprings &springs = *m_springs;
        indicator.left = springs.left.value();
        indicator.right = indicator.left + std::max(0.0, springs.width.value());
        // at rest it is the rest itself, also in its last bit
        if (!springs.left.isRunning() && !springs.width.isRunning()
            && m_position.indexIsChanging) {
            indicator = m_rests.at(m_position.index);
        }
        for (int i = 0; i < m_tabs.size(); ++i) {
            TabLook *look = lookOf(m_tabs.at(i));
            if (!look)
                continue;
            if (const StripSprings::Share *share = springs.shareOf(look))
                look->setShare(std::clamp(share->spring.value(), 0.0, 1.0));
        }
    } else {
        for (int i = 0; i < m_tabs.size(); ++i) {
            if (TabLook *look = lookOf(m_tabs.at(i)))
                look->setShare(shown ? TabMotion::selectedShare(i, m_position) : 0.0);
        }
    }
    if (m_indicatorShown == shown && m_indicator.left == indicator.left
        && m_indicator.right == indicator.right)
        return;
    m_indicatorShown = shown;
    m_indicator = indicator;
    emit indicatorChanged();
}

FlickableScroll *TabStrip::scroll()
{
    // kTabScrollDuration and Curves.ease (:1927)
    if (!m_scroll) {
        m_scroll = std::make_unique<FlickableScroll>(m_view, Qt::Horizontal,
                                                     int(TabMotion::duration), TabMotion::curve);
    }
    return m_scroll.get();
}

// The first and the last contentX; what fits stays at its start, which is on the right in a
// mirrored bar
std::pair<qreal, qreal> TabStrip::ends() const
{
    const auto [first, last] = Reveal::ends(m_view, Qt::Horizontal);
    if (!m_mirrored || last > first)
        return { first, last };
    const qreal end = m_view->property("originX").toReal()
            + m_view->property("contentWidth").toReal()
            + m_view->property("rightMargin").toReal() - m_view->width();
    return { end, end };
}

qreal TabStrip::place() const
{
    const auto [first, last] = ends();
    QList<double> places;
    for (const TabSpan &tab : m_spans)
        places << TabMotion::placeOf(tab, m_view->width(), first, last, m_mirrored);
    TabPosition at = m_position;
    // a running value does not scroll: the view has its own way to the index (:1958-1973)
    if (at.indexIsChanging)
        at.value = at.index;
    return TabMotion::placeAt(places, at);
}

bool TabStrip::focusBeside(QQuickItem *tab, int step)
{
    const QList<QPointer<QQuickItem>> tabs = tabsOfBar();
    const int way = m_mirrored ? -step : step;
    for (qsizetype i = tabs.indexOf(tab) + way; i >= 0 && i < tabs.size(); i += way) {
        if (!tabs.at(i)->isEnabled() || !tabs.at(i)->isVisible())
            continue;
        tabs.at(i)->forceActiveFocus(way > 0 ? Qt::TabFocusReason : Qt::BacktabFocusReason);
        return true;
    }
    return false;
}

void TabStrip::reveal(QQuickItem *tab)
{
    if (!m_scrollable || !m_view)
        return;
    const auto [first, last] = ends();
    const qreal contentX = m_view->property("contentX").toReal();
    const qreal place = Reveal::nearest(contentX, m_view->width(), tab->x(),
                                        tab->x() + tab->width(), first, last);
    if (place != contentX)
        scroll()->scrollTo(place, false);
}

} // namespace Material3
