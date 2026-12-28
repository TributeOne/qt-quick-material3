// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include "gesture/nopointer.h"

#include <QtQuick/QQuickItem>
#include <QtCore/QList>
#include <QtCore/QPointer>

#include <utility>

namespace Material3 {

// Keeps the pointer from everything in an item, and nothing an app uses: every item below it gets
// a mask that contains nothing as its containmentMask, and its own one back when the mask is
// taken. One mask on the item itself does not do, also when it clips: Qt goes on to the children
// of an item that does not contain the place, and leaves them out by the rectangle alone (Qt
// 6.11.3: qquickdeliveryagent.cpp:2183, qquickitem.cpp:6887).
//
// It always means "no pointer": there is no mask of another form to give it.
//
// Two of them may be on one item, as in a list in the body of another one: it has its own mask
// back when both are taken, in whichever order. A mask that somebody else has set meanwhile stays.
//
// For the time in which something goes: an item that comes meanwhile has no mask.
class PointerMask
{
    Q_DISABLE_COPY_MOVE(PointerMask)

public:
    PointerMask() = default;
    ~PointerMask() { take(); }

    bool isPut() const { return m_put; }

    void put(const QQuickItem *item)
    {
        take();
        m_put = true;
        maskBelow(item);
    }

    void take()
    {
        m_put = false;
        const auto masked = std::exchange(m_masked, {});
        for (const auto &[item, mask] : masked) {
            if (--mask->holders > 0)
                continue;
            if (item && item->containmentMask() == mask)
                item->setContainmentMask(mask->own);
            delete mask;
        }
    }

private:
    // One for an item, which knows what the item had before
    struct Mask : NoPointer
    {
        QPointer<QObject> own;
        int holders = 1;
    };

    void maskBelow(const QQuickItem *item)
    {
        const QList<QQuickItem *> children = item->childItems();
        for (QQuickItem *child : children) {
            QObject *own = child->containmentMask();
            auto *mask = dynamic_cast<Mask *>(own);
            if (mask) {
                ++mask->holders;
            } else {
                mask = new Mask;
                mask->own = own;
                child->setContainmentMask(mask);
            }
            m_masked.append({ child, mask });
            maskBelow(child);
        }
    }

    bool m_put = false;
    QList<std::pair<QPointer<QQuickItem>, Mask *>> m_masked;
};

} // namespace Material3
