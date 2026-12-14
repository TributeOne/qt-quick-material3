// SPDX-License-Identifier: BSD-3-Clause
#include "shaderwarmup.h"
#include "ink/moduleitem_p.h"

#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtQuick/QSGRendererInterface>
#include <QtQml/QQmlContext>
#include <QtQml/QQmlEngine>

namespace Material3 {

namespace {

// Holds what is drawn. It makes it when the window polishes its items for a picture, the last
// moment for it, so that a window that is never shown makes nothing, and goes when that picture is
// done.
class WaysItem : public QQuickItem
{
public:
    WaysItem(QQuickWindow *window, QQmlContext *context)
    {
        // createModuleItem() asks for it
        QQmlEngine::setContextForObject(this, context);
        setFlag(ItemHasContents); // for updatePaintNode()
        // below the background that an ApplicationWindow has at -1
        setZ(-1000);
        setParentItem(window->contentItem());
        polish();
    }

protected:
    void updatePolish() override
    {
        if (m_made)
            return;
        m_made = true;
        if (window()->rendererInterface()->graphicsApi() == QSGRendererInterface::Software) {
            deleteLater();
            return;
        }
        // Outside of the window, where nothing of it can be seen. Qt Quick leaves out what is
        // hidden or fully transparent, not what lies outside. This item itself stays at 0, 0
        // without a size, so that it adds nothing to the childrenRect of the window's content.
        createModuleItem("ShaderWays", this,
                         { { QStringLiteral("parent"), QVariant::fromValue<QQuickItem *>(this) },
                           { QStringLiteral("x"), -10000 } });
        update();
    }

    // Called for the picture that has the items, while the window's thread waits: every end of a
    // picture from here on is that of this one or a later one. Connected before, the end of an
    // earlier picture, still being drawn on the render thread, would count.
    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *) override
    {
        if (m_made && !m_drawn) {
            m_drawn = true;
            connect(window(), &QQuickWindow::afterFrameEnd, this, &QObject::deleteLater,
                    Qt::QueuedConnection);
        }
        return node;
    }

private:
    bool m_made = false;
    bool m_drawn = false;
};

} // namespace

ShaderWarmup::ShaderWarmup(QObject *parent) : QObject(parent) { }

ShaderWarmup::~ShaderWarmup()
{
    delete m_ways;
}

// An object in a window or among the children of an item has that as its parent object
void ShaderWarmup::componentComplete()
{
    for (QObject *above = parent(); above; above = above->parent()) {
        if (auto *window = qobject_cast<QQuickWindow *>(above)) {
            begin(window);
            return;
        }
        if (auto *item = qobject_cast<QQuickItem *>(above)) {
            if (item->window())
                begin(item->window());
            else
                connect(item, &QQuickItem::windowChanged, this, &ShaderWarmup::begin);
            return;
        }
    }
    qmlWarning(this) << "it belongs into a window";
}

void ShaderWarmup::begin(QQuickWindow *window)
{
    if (!window || m_begun)
        return;
    m_begun = true;
    m_ways = new WaysItem(window, qmlContext(this));
}

} // namespace Material3
