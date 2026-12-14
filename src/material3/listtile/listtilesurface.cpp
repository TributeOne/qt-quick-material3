// SPDX-License-Identifier: BSD-3-Clause
#include "listtilesurface.h"

#include <QtQuick/QQuickWindow>
#include <QtQuick/QSGRectangleNode>

namespace Material3 {

ListTileSurface::ListTileSurface(QQuickItem *parent) : QQuickItem(parent)
{
    m_ink.setPlace("ListTileInk", this);
    connect(&m_ink, &InkOnNeed::begunChanged, this, &ListTileSurface::inkChanged);
}

void ListTileSurface::setControl(QQuickItem *control)
{
    if (m_ink.control() == control)
        return;
    m_ink.setControl(control);
    emit controlChanged();
}

void ListTileSurface::setHovered(bool hovered)
{
    if (isHovered() == hovered)
        return;
    m_ink.setHovered(hovered);
    emit hoveredChanged();
}

void ListTileSurface::setInteractive(bool interactive)
{
    if (m_interactive == interactive)
        return;
    m_interactive = interactive;
    emit interactiveChanged();
}

void ListTileSurface::setColor(const QColor &color)
{
    if (m_color == color)
        return;
    m_color = color;
    // it stays set: an item that loses it keeps its last node
    if (color.alpha() > 0)
        setFlag(ItemHasContents);
    update();
    emit colorChanged();
}

QSGNode *ListTileSurface::updatePaintNode(QSGNode *node, UpdatePaintNodeData *)
{
    if (width() <= 0 || height() <= 0 || m_color.alpha() == 0) {
        delete node;
        return nullptr;
    }
    auto *fill = static_cast<QSGRectangleNode *>(node);
    if (!fill)
        fill = window()->createRectangleNode();
    fill->setRect(boundingRect());
    fill->setColor(m_color);
    return fill;
}

} // namespace Material3
