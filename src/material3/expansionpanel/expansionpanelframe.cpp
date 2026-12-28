// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library, see expansionpanelframe.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "expansionpanelframe.h"

#include "expansionpanelslayout.h"

#include <QtGui/QKeyEvent>

#include <algorithm>

namespace Material3 {

ExpansionPanelFrame::ExpansionPanelFrame(QQuickItem *parent) : QQuickItem(parent) { }

ExpansionPanelsLayout *ExpansionPanelFrame::list() const
{
    return m_list;
}

void ExpansionPanelFrame::tellList()
{
    if (m_list)
        m_list->panelChanged();
}

// Puts an item of the app's into its place among those of the QML file, once both are there
void ExpansionPanelFrame::adopt(QQuickItem *item, QQuickItem *parent)
{
    if (!item || !parent)
        return;
    item->setParentItem(parent);
    // before the arrow, for the Tab key and for assistive technology
    if (parent == m_row && m_icon && m_icon->parentItem() == m_row)
        item->stackBefore(m_icon);
}

void ExpansionPanelFrame::setHeader(QQuickItem *header)
{
    if (m_header == header)
        return;
    if (m_header) {
        disconnect(m_header, nullptr, this, nullptr);
        if (m_header->parentItem() == m_row)
            m_header->setParentItem(nullptr);
    }
    m_header = header;
    if (m_header) {
        adopt(m_header, m_row);
        connect(m_header, &QQuickItem::heightChanged, this, &ExpansionPanelFrame::tellList);
        connect(m_header, &QQuickItem::implicitWidthChanged, this, &ExpansionPanelFrame::tellList);
    }
    tellList();
    emit headerChanged();
}

void ExpansionPanelFrame::setBody(QQuickItem *body)
{
    if (m_body == body)
        return;
    m_bodyMask.take();
    if (m_body) {
        disconnect(m_body, nullptr, this, nullptr);
        if (m_body->parentItem() == m_bodyHolder)
            m_body->setParentItem(nullptr);
    }
    m_body = body;
    if (m_body) {
        adopt(m_body, m_bodyHolder);
        connect(m_body, &QQuickItem::heightChanged, this, &ExpansionPanelFrame::tellList);
    }
    tellList();
    emit bodyChanged();
}

void ExpansionPanelFrame::setRow(QQuickItem *row)
{
    if (m_row == row)
        return;
    m_row = row;
    adopt(m_header, m_row);
    emit partsChanged();
}

void ExpansionPanelFrame::setExpandIcon(QQuickItem *icon)
{
    if (m_icon == icon)
        return;
    if (m_icon)
        disconnect(m_icon, nullptr, this, nullptr);
    m_icon = icon;
    if (m_icon) {
        connect(m_icon, &QQuickItem::widthChanged, this, &ExpansionPanelFrame::tellList);
        connect(m_icon, &QQuickItem::heightChanged, this, &ExpansionPanelFrame::tellList);
    }
    adopt(m_header, m_row);
    emit partsChanged();
}

void ExpansionPanelFrame::setBodyBox(QQuickItem *box)
{
    if (m_bodyBox == box)
        return;
    m_bodyBox = box;
    emit partsChanged();
}

void ExpansionPanelFrame::setBodyHolder(QQuickItem *holder)
{
    if (m_bodyHolder == holder)
        return;
    m_bodyHolder = holder;
    adopt(m_body, m_bodyHolder);
    emit partsChanged();
}

void ExpansionPanelFrame::setExpanded(bool expanded)
{
    if (m_list && m_list->hasTheState())
        return;
    applyExpanded(expanded);
}

void ExpansionPanelFrame::applyExpanded(bool expanded)
{
    if (m_expanded == expanded)
        return;
    m_expanded = expanded;
    // ExcludeFocus around the child that fades out (flutter: widgets/animated_cross_fade.dart),
    // from the moment it begins to
    if (!expanded && m_list) {
        keepFocus();
        watchFocus(window());
    } else {
        watchFocus(nullptr);
    }
    tellList();
    emit expandedChanged();
}

void ExpansionPanelFrame::setCanTapOnHeader(bool canTapOnHeader)
{
    if (m_canTapOnHeader == canTapOnHeader)
        return;
    m_canTapOnHeader = canTapOnHeader;
    emit canTapOnHeaderChanged();
}

void ExpansionPanelFrame::setValue(const QVariant &value)
{
    if (m_value == value)
        return;
    m_value = value;
    if (m_list)
        m_list->valuesChanged();
    emit valueChanged();
}

void ExpansionPanelFrame::setSplashColor(const QColor &color)
{
    if (m_splashColor == color)
        return;
    m_splashColor = color;
    emit splashColorChanged();
}

void ExpansionPanelFrame::setHighlightColor(const QColor &color)
{
    if (m_highlightColor == color)
        return;
    m_highlightColor = color;
    emit highlightColorChanged();
}

void ExpansionPanelFrame::setMirrored(bool mirrored)
{
    if (m_mirrored == mirrored)
        return;
    m_mirrored = mirrored;
    tellList();
    emit mirroredChanged();
}

void ExpansionPanelFrame::press()
{
    if (m_list)
        m_list->press(this);
}

void ExpansionPanelFrame::itemChange(ItemChange change, const ItemChangeData &value)
{
    if (change == ItemParentHasChanged) {
        auto *list = qobject_cast<ExpansionPanelsLayout *>(value.item);
        if (m_list != list) {
            // nobody is left to end the way of the body
            watchFocus(nullptr);
            m_bodyMask.take();
            m_list = list;
            emit listChanged();
        }
    }
    if (change == ItemSceneChange && m_watched)
        watchFocus(value.window);
    QQuickItem::itemChange(change, value);
}

void ExpansionPanelFrame::watchFocus(QQuickWindow *window)
{
    if (m_watched == window)
        return;
    if (m_watched) {
        m_watched->removeEventFilter(this);
        disconnect(m_watched, &QQuickWindow::activeFocusItemChanged, this,
                   &ExpansionPanelFrame::passFocusOn);
    }
    m_watched = window;
    m_tabbing = 0;
    if (m_watched) {
        m_watched->installEventFilter(this);
        connect(m_watched, &QQuickWindow::activeFocusItemChanged, this,
                &ExpansionPanelFrame::passFocusOn);
    }
}

bool ExpansionPanelFrame::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        const auto *press = static_cast<const QKeyEvent *>(event);
        const bool back = press->key() == Qt::Key_Backtab
                || (press->key() == Qt::Key_Tab && press->modifiers().testFlag(Qt::ShiftModifier));
        m_tabbing = back ? -1 : press->key() == Qt::Key_Tab ? 1 : 0;
    } else if (event->type() == QEvent::KeyRelease || event->type() == QEvent::MouseButtonPress
               || event->type() == QEvent::TouchBegin) {
        m_tabbing = 0;
    }
    return QQuickItem::eventFilter(watched, event);
}

bool ExpansionPanelFrame::isInBody(const QQuickItem *item) const
{
    return m_body && item && (item == m_body || m_body->isAncestorOf(item));
}

// With the Tab key to the next stop outside of the body, otherwise to the arrow
void ExpansionPanelFrame::passFocusOn()
{
    QQuickItem *focused = m_watched ? m_watched->activeFocusItem() : nullptr;
    if (!isInBody(focused))
        return;
    if (m_tabbing != 0) {
        const bool forward = m_tabbing > 0;
        // a chain that never comes back to where it began is left alone after so many stops
        constexpr int mostStops = 10000;
        QQuickItem *next = focused;
        for (int i = 0; i < mostStops; ++i) {
            next = next->nextItemInFocusChain(forward);
            if (!next || next == focused)
                break;
            if (!isInBody(next)) {
                next->forceActiveFocus(forward ? Qt::TabFocusReason : Qt::BacktabFocusReason);
                return;
            }
        }
    }
    if (m_icon)
        m_icon->forceActiveFocus(Qt::OtherFocusReason);
}

// The focus in the body goes to the arrow, where it can be seen and go on from. The source gives
// it to what had it before in the scope (flutter: widgets/focus_manager.dart); Qt would leave
// the scope without one when the body is hidden.
void ExpansionPanelFrame::keepFocus()
{
    if (!m_body || !m_icon)
        return;
    const QQuickItem *scope = parentItem();
    while (scope && !scope->isFocusScope() && scope->parentItem())
        scope = scope->parentItem();
    const QQuickItem *focused = scope ? scope->scopedFocusItem() : nullptr;
    if (isInBody(focused))
        m_icon->setFocus(true, Qt::OtherFocusReason);
}

void ExpansionPanelFrame::giveWidth(double width, const ExpansionPanelMotion &motion)
{
    // seen before it is measured: a positioner places its children only then
    if (m_bodyBox && motion.hasBody())
        m_bodyBox->setVisible(true);
    // without a width yet nothing is laid out: every text would be a column of letters first
    if (width <= 0.0)
        return;
    if (m_header) {
        const QMarginsF margin = motion.margin();
        m_header->setWidth(std::max(0.0, width - iconWidth() - iconMargin - margin.left()
                                             - margin.right()));
    }
    for (QQuickItem *item : { m_bodyBox, m_bodyHolder, m_body.data() }) {
        if (item)
            item->setWidth(width);
    }
}

double ExpansionPanelFrame::place(const ExpansionPanelMotion &motion,
                                  const MergeableMaterial &material, qsizetype index)
{
    m_topDivider = material.topDivider(index);
    m_bottomDivider = material.bottomDivider(index);
    m_topRadius = material.topRadius(index);
    m_bottomRadius = material.bottomRadius(index);
    m_iconTurns = motion.iconTurns();
    m_bodyOpacity = motion.bodyOpacity();

    // the Row of the source, whose children stand in its middle (EP:434-449). A header that is
    // lower than its box stands at the top of that: the source makes it as high.
    const QMarginsF margin = motion.margin();
    const double box = margin.top() + margin.bottom()
            + std::max(minimumHeaderHeight, m_header ? m_header->height() : 0.0);
    const double rowHeight = std::max(box, iconHeight());
    if (m_header) {
        m_header->setPosition({ (m_mirrored ? iconWidth() + iconMargin : 0.0) + margin.left(),
                                (rowHeight - box) / 2 + margin.top() });
    }
    // the border lies inside the slice and keeps its width free (flutter: widgets/container.dart,
    // Container's padding with that of its decoration)
    const double top = m_topDivider.width;
    if (m_row) {
        m_row->setPosition({ 0.0, top });
        m_row->setSize({ width(), rowHeight });
    }
    const double shown = motion.bodyHeight();
    if (m_bodyBox) {
        m_bodyBox->setY(top + rowHeight);
        m_bodyBox->setHeight(shown);
    }
    const bool hasBody = motion.hasBody();
    if (!hasBody) {
        if (m_bodyBox)
            m_bodyBox->setVisible(false);
        watchFocus(nullptr);
    }
    if (hasBody && !m_expanded && m_bodyHolder) {
        if (!m_bodyMask.isPut())
            m_bodyMask.put(m_bodyHolder);
    } else if (m_bodyMask.isPut()) {
        m_bodyMask.take();
    }
    if (m_bodyHolder)
        m_bodyHolder->setHeight(wholeBodyHeight());
    setImplicitWidth((m_header ? m_header->implicitWidth() : 0.0) + iconWidth()
                     + iconMargin);
    emit moved();
    return top + rowHeight + shown + m_bottomDivider.width;
}

} // namespace Material3
