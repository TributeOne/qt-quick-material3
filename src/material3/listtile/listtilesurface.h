// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include "ink/inkonneed.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtGui/QColor>

namespace Material3 {

// The container of a list tile that makes its ink with the first hover, focus or press: the fill
// alone, and then a ListTileInk in it (InkOnNeed). The background of ListTile, CheckboxListTile,
// RadioListTile and the style's ItemDelegate, and nothing an app uses. At rest, in a tile without a
// fill, it is one item that draws nothing.
//
// It contains no point, for the reason written in ListTileBackground.qml.
class ListTileSurface : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *control READ control WRITE setControl NOTIFY controlChanged FINAL)
    Q_PROPERTY(bool hovered READ isHovered WRITE setHovered NOTIFY hoveredChanged FINAL)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY colorChanged FINAL)
    // false: the tile shows no state (ListTileBackground.interactive)
    Q_PROPERTY(bool interactive READ isInteractive WRITE setInteractive NOTIFY interactiveChanged
               FINAL)
    // The ink, null until it was needed
    Q_PROPERTY(QQuickItem *ink READ ink NOTIFY inkChanged FINAL)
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
    bool isInteractive() const { return m_interactive; }
    void setInteractive(bool interactive);
    QQuickItem *ink() const { return m_ink.ink(); }

    bool contains(const QPointF &) const override { return false; }

signals:
    void controlChanged();
    void hoveredChanged();
    void colorChanged();
    void interactiveChanged();
    void inkChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *data) override;

private:
    InkOnNeed m_ink { this };
    QColor m_color { 0, 0, 0, 0 };
    bool m_interactive = true;
};

} // namespace Material3
