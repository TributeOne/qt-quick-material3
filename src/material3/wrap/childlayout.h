// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QList>
#include <QtCore/QSet>

namespace Material3 {

// An item that places its children itself, in their order, and nothing an app uses: what Wrap and
// the rows of a SimpleDialog share, the watch over the children. Qt's positioners have it, but
// their classes are private.
//
// The children are placed anew when one comes, goes, is hidden or shown or has another size, and
// when the item has another width: at once while there is no window, so that a closed dialog asks
// for the right size, otherwise before the next frame. As with Qt's positioners a child that is
// not visible has no place.
//
// Not told is a change of the order alone, a model that moves a row: Qt has no public signal for
// it. An app that does that calls forceLayout() then.
class ChildLayout : public QQuickItem
{
    Q_OBJECT
    QML_ANONYMOUS

public:
    explicit ChildLayout(QQuickItem *parent = nullptr);
    ~ChildLayout() override;

    // Places the children now
    Q_INVOKABLE void forceLayout();

protected:
    // Places the children that are shown and sets the implicit size
    virtual void arrange(const QList<QQuickItem *> &children) = 0;
    // Whether the layout itself has hidden the child, for want of room: such a child is still
    // given to arrange(), which may show it again (a MaterialButtonGroup does that)
    virtual bool isHiddenByLayout(const QQuickItem *child) const
    {
        Q_UNUSED(child)
        return false;
    }

    // For a layout that sets the sizes of its children itself and reads its own size after
    // it has set it: while this is set inside arrange(), what a child or the item itself
    // tells of that asks for no second arrangement. A FloatingActionButtonMenu sets it, which
    // would otherwise place its items twice in every step of its motion.
    void setArrangesOnce(bool once) { m_once = once; }

    void componentComplete() override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    void updatePolish() override;

protected slots:
    void changed();

private:
    void arrangeOnce();

    // The children that were hidden when this item was last seen: below a hidden item each one
    // says that it is not visible
    QSet<const QQuickItem *> m_hidden;
    bool m_arranging = false;
    bool m_again = false;
    bool m_once = false;
};

} // namespace Material3
