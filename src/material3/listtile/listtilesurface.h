// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include "ink/inkonneed.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtGui/QColor>

namespace Material3 {

// The container of a list tile that makes its ink with the first hover, focus or press: the fill
// alone, and then a ListTileInk in it (InkOnNeed). The background of RadioListTile, and nothing
// an app uses. At rest, in a tile without a fill, it is one item that draws nothing.
//
// It contains no point, for the reason written in ListTileBackground.qml.
class ListTileSurface : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *control READ control WRITE setControl NOTIFY controlChanged FINAL)
    Q_PROPERTY(bool hovered READ isHovered WRITE setHovered NOTIFY hoveredChanged FINAL)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY colorChanged FINAL)
    QML_ELEMENT

public:
    explicit ListTileSurface(QQuickItem *parent = nullptr);

    // The tile, whose down and visualFocus the ink shows
    QQuickItem *control() const { return m_ink.control(); }
    void setControl(QQuickItem *control);
    // A mouse over the tile, never a finger (HoverSensor)
    bool isHovered() const { return m_ink.isHovered(); }
    void setHovered(bool hovered);
    // The fill
    QColor color() const { return m_color; }
    void setColor(const QColor &color);

    bool contains(const QPointF &) const override { return false; }

signals:
    void controlChanged();
    void hoveredChanged();
    void colorChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *data) override;

private:
    InkOnNeed m_ink { this };
    QColor m_color { 0, 0, 0, 0 };
};

} // namespace Material3
