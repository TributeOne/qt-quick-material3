// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and from the Flutter framework, see expansionframe.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "expansionframe.h"

#include "color/colormath.h"
#include "motion/easings.h"
#include "motion/itemseen.h"

#include <QtGui/QAccessible>
#include <QtQml/QQmlContext>
#include <QtQml/QQmlInfo>
#include <QtQml/qqml.h>
#include <QtQuick/QQuickWindow>
#include <QtQuick/QSGRectangleNode>
#include <QtCore/QTimerEvent>

namespace Material3 {

#ifdef Q_OS_IOS
int ExpansionFrame::announcementDelay = 1000; // ET:586
#else
int ExpansionFrame::announcementDelay = 0;
#endif

ExpansionFrame::ExpansionFrame(QQuickItem *parent) : QQuickItem(parent)
{
    setFlag(ItemHasContents); // the lines
}

double ExpansionFrame::shareAt(double value)
{
    // Curves.easeIn (flutter: animation/curves.dart:1529)
    static constexpr Cubic easeIn { 0.42, 0.0, 1.0, 1.0 };
    return easeIn.transform(value);
}

double ExpansionFrame::lineShareAt(double value)
{
    // Curves.easeOut (flutter: animation/curves.dart:1632)
    static constexpr Cubic easeOut { 0.0, 0.0, 0.58, 1.0 };
    return easeOut.transform(value);
}

void ExpansionFrame::setExpanded(bool expanded)
{
    if (m_expanded == expanded)
        return;
    m_expanded = expanded;
    if (isComponentComplete()) {
        if (m_new || !isInSight(this)) {
            settle();
        } else {
            // the row of a view that is another one in this step is told of it later
            // (beginAnew())
            listenToReuse(this, SLOT(beginAnew()));
            if (expanded)
                makeBody();
            // what is made may have closed the tile again
            m_controller.run(m_expanded);
            if (m_controller.running) {
                layOut();
                MotionClock::run(this);
            } else {
                settle();
            }
            m_announcement.start(announcementDelay, this);
        }
    }
    emit expandedChanged();
}

void ExpansionFrame::setExpandable(bool expandable)
{
    if (m_expandable == expandable)
        return;
    m_expandable = expandable;
    emit expandableChanged();
}

void ExpansionFrame::setContent(QQmlComponent *content)
{
    if (m_content == content)
        return;
    m_content = content;
    if (isComponentComplete()) {
        const bool open = m_body || m_expanded;
        removeBody();
        if (open)
            makeBody();
        layOut();
    }
    emit contentChanged();
}

void ExpansionFrame::setHeader(QQuickItem *header)
{
    if (m_header == header)
        return;
    if (m_header)
        disconnect(m_header, nullptr, this, nullptr);
    m_header = header;
    if (m_header) {
        m_header->setParentItem(this);
        connect(m_header, &QQuickItem::heightChanged, this, &ExpansionFrame::layOut);
        connect(m_header, &QQuickItem::implicitWidthChanged, this, &ExpansionFrame::layOut);
        passWidth();
    }
    layOut();
    emit headerChanged();
}

void ExpansionFrame::setColorScheme(const ColorScheme &colors)
{
    if (m_colors == colors)
        return;
    m_colors = colors;
    update();
    emit colorSchemeChanged();
    emit moved();
}

// collapsedIconColor and iconColor (ETD:27, 21)
QColor ExpansionFrame::iconColor() const
{
    return mixColors(m_colors.onSurfaceVariant(), m_colors.primary(),
                     shareAt(m_controller.value));
}

void ExpansionFrame::tap()
{
    // a handler may remove the tile
    const QPointer<ExpansionFrame> tile(this);
    if (m_expandable) {
        setExpanded(!m_expanded);
        if (tile)
            emit toggled();
    }
    if (tile)
        emit clicked();
}

void ExpansionFrame::componentComplete()
{
    QQuickItem::componentComplete();
    beginAnew();
}

void ExpansionFrame::itemChange(ItemChange change, const ItemChangeData &value)
{
    // nobody sees the rest of the way; also without a parent
    if (change == ItemVisibleHasChanged && !value.boolValue && m_controller.running)
        settle();
    QQuickItem::itemChange(change, value);
}

void ExpansionFrame::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.width() != oldGeometry.width())
        passWidth();
    update();
}

// What is shown now is there for the first time, up to the next frame: also the changes that
// follow in this step belong to it
void ExpansionFrame::beginAnew()
{
    if (!isComponentComplete())
        return;
    m_new = true;
    polish();
    settle();
}

void ExpansionFrame::updatePolish()
{
    QQuickItem::updatePolish();
    m_new = false;
}

void ExpansionFrame::timerEvent(QTimerEvent *event)
{
    if (event->timerId() != m_announcement.timerId()) {
        QQuickItem::timerEvent(event);
        return;
    }
    m_announcement.stop();
    if (QAccessible::isActive())
        emit announced();
}

void ExpansionFrame::settle()
{
    m_announcement.stop();
    m_controller.setValue(m_expanded ? 1.0 : 0.0);
    if (m_expanded)
        makeBody();
    else
        removeBody();
    layOut();
    emit moved();
}

void ExpansionFrame::advance(double milliseconds)
{
    // settled meanwhile
    if (!m_controller.running)
        return;
    m_controller.advance(milliseconds);
    if (m_controller.status == AnimationController::Dismissed)
        removeBody();
    layOut();
    emit moved();
}

void ExpansionFrame::makeBody()
{
    if (m_body || !m_content)
        return;
    QQmlContext *context = m_content->creationContext();
    QObject *object = m_content->beginCreate(context ? context : qmlContext(this));
    auto *made = qobject_cast<QQuickItem *>(object);
    if (!made) {
        if (object) {
            m_content->completeCreate();
            delete object;
            qmlWarning(this) << "the content of an ExpansionTile has to be an Item";
        } else {
            qmlWarning(this, m_content->errors());
        }
        return;
    }
    m_body = new QQuickItem(this);
    m_body->setClip(true);
    m_made = made;
    made->setParent(m_body);
    // its place and its width before its bindings are evaluated, so that the texts in it are
    // laid out once
    passWidth();
    made->setParentItem(m_body);
    m_content->completeCreate();
    // completed() may have closed the tile
    if (m_made != made)
        return;
    passWidth();
    connect(made, &QQuickItem::heightChanged, this, &ExpansionFrame::layOut);
    emit bodyItemChanged();
}

void ExpansionFrame::removeBody()
{
    if (!m_body)
        return;
    keepFocus();
    QQuickItem *body = m_body;
    if (m_made)
        disconnect(m_made, nullptr, this, nullptr);
    m_body = nullptr;
    m_made = nullptr;
    // One of its own handlers may have closed the tile. The content keeps its parent, which
    // its bindings read, until it goes.
    body->setVisible(false);
    body->deleteLater();
    emit bodyItemChanged();
}

// The focus in the content goes to the header, where it can be seen and go on from. The source
// gives it to what had it before in the scope (flutter: widgets/focus_manager.dart), which is
// the header where the keyboard came from there. Qt would leave the scope without one.
void ExpansionFrame::keepFocus()
{
    if (!m_header)
        return;
    const QQuickItem *scope = parentItem();
    while (scope && !scope->isFocusScope() && scope->parentItem())
        scope = scope->parentItem();
    const QQuickItem *focused = scope ? scope->scopedFocusItem() : nullptr;
    if (focused && m_body->isAncestorOf(focused))
        m_header->setFocus(true, Qt::OtherFocusReason);
}

// Without a width yet nothing is laid out: every text would be a column of letters first
void ExpansionFrame::passWidth()
{
    if (m_header)
        m_header->setWidth(width());
    if (width() <= 0.0)
        return;
    if (m_body)
        m_body->setWidth(width());
    if (m_made)
        m_made->setWidth(width());
}

void ExpansionFrame::layOut()
{
    const double headerHeight = m_header ? m_header->height() : 0.0;
    if (m_header) {
        m_header->setY(lineWidth);
        setImplicitWidth(m_header->implicitWidth());
    }
    double shown = 0.0;
    if (m_body && m_made) {
        const double height = m_made->height();
        shown = height * shareAt(m_controller.value);
        m_body->setY(lineWidth + headerHeight);
        m_body->setHeight(shown);
        m_made->setY((shown - height) / 2);
    }
    setImplicitHeight(lineWidth + headerHeight + shown + lineWidth);
    update();
}

// The border of the tile, at its top and its bottom, from transparent to the theme's
// dividerColor (ET:841-857, 732), which is the color scheme's outline in Material 3
// (theme_data.dart:551). Nothing at all while it is transparent.
QSGNode *ExpansionFrame::updatePaintNode(QSGNode *node, UpdatePaintNodeData *)
{
    const double share = lineShareAt(m_controller.value);
    if (share == 0.0 || width() <= 0.0) {
        delete node;
        return nullptr;
    }
    const QColor color = mixColors(QColor(0, 0, 0, 0), m_colors.outline(), share);
    if (!node) {
        node = new QSGNode;
        for (int i = 0; i < 2; ++i)
            node->appendChildNode(window()->createRectangleNode());
    }
    auto *top = static_cast<QSGRectangleNode *>(node->firstChild());
    auto *bottom = static_cast<QSGRectangleNode *>(node->lastChild());
    top->setRect(0.0, 0.0, width(), lineWidth);
    bottom->setRect(0.0, height() - lineWidth, width(), lineWidth);
    top->setColor(color);
    bottom->setColor(color);
    return node;
}

} // namespace Material3
