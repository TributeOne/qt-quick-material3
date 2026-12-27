// SPDX-License-Identifier: BSD-3-Clause
#include "childlayout.h"

namespace Material3 {

ChildLayout::ChildLayout(QQuickItem *parent) : QQuickItem(parent) { }

ChildLayout::~ChildLayout()
{
    // the children are let go by ~QQuickItem(), and tell then that they are not visible
    const QList<QQuickItem *> children = childItems();
    for (const QQuickItem *child : children)
        disconnect(child, nullptr, this, nullptr);
}

void ChildLayout::changed()
{
    if (m_arranging)
        m_again = !m_once || m_again; // the answer of a child to its new size, or of an app to that
    else if (window())
        polish();
    else
        forceLayout();
}

void ChildLayout::forceLayout()
{
    if (!isComponentComplete() || m_arranging)
        return;
    // again where a child answers, without a window at once, and not for ever
    for (int i = 0; i < 3 && (i == 0 || m_again); ++i) {
        m_again = false;
        arrangeOnce();
        if (window())
            break;
    }
    if (m_again && window())
        polish();
    m_again = false;
}

void ChildLayout::arrangeOnce()
{
    m_arranging = true;
    const QList<QQuickItem *> children = childItems();
    if (isVisible()) {
        m_hidden.clear();
        for (const QQuickItem *child : children) {
            if (!child->isVisible() && !isHiddenByLayout(child))
                m_hidden.insert(child);
        }
    }
    QList<QQuickItem *> shown;
    shown.reserve(children.size());
    for (QQuickItem *child : children) {
        if (!m_hidden.contains(child))
            shown.append(child);
    }
    arrange(shown);
    m_once = false;
    m_arranging = false;
}

void ChildLayout::updatePolish()
{
    QQuickItem::updatePolish();
    forceLayout();
}

void ChildLayout::componentComplete()
{
    QQuickItem::componentComplete();
    forceLayout();
}

void ChildLayout::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.width() == oldGeometry.width())
        return;
    if (m_arranging)
        m_again = !m_once || m_again;
    else
        forceLayout();
}

void ChildLayout::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickItem::itemChange(change, value);
    if (change == ItemChildAddedChange) {
        connect(value.item, &QQuickItem::widthChanged, this, &ChildLayout::changed);
        connect(value.item, &QQuickItem::heightChanged, this, &ChildLayout::changed);
        connect(value.item, &QQuickItem::implicitWidthChanged, this, &ChildLayout::changed);
        connect(value.item, &QQuickItem::visibleChanged, this, &ChildLayout::changed);
        changed();
    } else if (change == ItemChildRemovedChange) {
        disconnect(value.item, nullptr, this, nullptr);
        m_hidden.remove(value.item);
        changed();
    } else if (change == ItemVisibleHasChanged && value.boolValue) {
        forceLayout();
    }
}

} // namespace Material3
