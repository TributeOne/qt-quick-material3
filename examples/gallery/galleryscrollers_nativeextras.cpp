// SPDX-License-Identifier: BSD-3-Clause
// GalleryScrollers (galleryscrollers.h) of a gallery built with MATERIAL3_GALLERY_NATIVEEXTRAS
// (docs/decisions/0020): every Flickable of a page or a popup, but a menu's list
// (adoptsChildren()), gets a PlatformScroller of the project qt-native-extras (its module
// NativeExtras.Physics), which scrolls with the original's scroll physics, so the gallery
// scrolls as the counter gallery does (tools/gallery_reference). The pages stay as they
// are: the scrollers are added to them from here, and nothing in the gallery's QML imports
// the other project. A RefreshIndicator hears from the scroller of its list.
#include "galleryscrollers.h"

#include "platformscroller.h"

#include "refreshindicator/refreshpull.h"

#include <QtCore/QByteArray>
#include <QtCore/QDebug>
#include <QtCore/QLatin1String>
#include <QtCore/QString>
#include <QtQuick/QQuickItem>

namespace Gallery {

namespace {

using Material3::RefreshPull;
using NativeExtras::PlatformScroller;
using NativeExtras::PlatformScrollerAttached;

constexpr char watchedProperty[] = "_galleryScrollersWatched";

// Qt Quick's classes are private headers; the meta object names them
bool isFlickable(const QQuickItem *item)
{
    return item->inherits("QQuickFlickable");
}

// A control with a horizontal gesture of its own: a finger's press on it goes on at once
// instead of being held for the press timeout, so the control sees the touch before the
// scroller's vertical drag may win (PlatformScroller.pressAtOnce, platformscroller.h)
bool hasOwnDrag(const QQuickItem *item)
{
    return item->inherits("QQuickSlider") || item->inherits("QQuickRangeSlider")
            || item->inherits("QQuickSwitch") || item->inherits("QQuickDial");
}

PlatformScroller *scrollerOf(const QQuickItem *flickable)
{
    const QList<QQuickItem *> children = flickable->childItems();
    for (QQuickItem *child : children) {
        auto *scroller = qobject_cast<PlatformScroller *>(child);
        if (scroller && scroller->target() == flickable)
            return scroller;
    }
    return nullptr;
}

// The list of a Menu (the style's MenuEntries) or of a Container such as DialogButtonBox
// (Qt's Basic one is a ListView). Both take every item that becomes a child of their
// contentItem as one more entry of their own (QQuickMenuPrivate::itemChildAdded,
// QQuickContainerPrivate::itemChildAdded, Qt 6.11): a scroller made a child of the list
// (PlatformScroller::setTarget) and its press catcher would become two more entries, each
// as tall as the list, and the menu would grow to the window's height. Such a list keeps
// its Flickable's own scrolling. A Menu's contentItem lies in the popup's item, whose
// QObject parent is the Menu; a Container's lies in the Container itself.
bool adoptsChildren(const QQuickItem *flickable)
{
    const QQuickItem *parent = flickable->parentItem();
    if (!parent)
        return false;
    const QObject *owner = parent->inherits("QQuickPopupItem") ? parent->parent() : parent;
    return owner && (owner->inherits("QQuickMenu") || owner->inherits("QQuickContainer"))
            && owner->property("contentItem").value<QQuickItem *>() == flickable;
}

bool insideFlickable(const QQuickItem *item)
{
    for (const QQuickItem *parent = item->parentItem(); parent; parent = parent->parentItem()) {
        if (isFlickable(parent))
            return true;
    }
    return false;
}

void markPressAtOnce(QQuickItem *item)
{
    auto *attached = qobject_cast<PlatformScrollerAttached *>(
            qmlAttachedPropertiesObject<PlatformScroller>(item, true));
    if (attached)
        attached->setPressAtOnce(true);
}

// What an app binds in QML (README.md), made here for a RefreshIndicator over a list that has a
// scroller by now
void attachPulls(QQuickItem *item)
{
    const QList<QQuickItem *> children = item->childItems();
    for (QQuickItem *child : children)
        attachPulls(child);
    auto *pull = qobject_cast<RefreshPull *>(item);
    PlatformScroller *scroller = pull && pull->target() ? scrollerOf(pull->target()) : nullptr;
    if (!scroller || pull->property(watchedProperty).toBool())
        return;
    pull->setProperty(watchedProperty, true);
    QObject::connect(scroller, &PlatformScroller::dragDistanceChanged, pull, [pull, scroller] {
        pull->setDragDistance(scroller->dragDistance());
    });
    QObject::connect(scroller, &PlatformScroller::draggingChanged, pull, [pull, scroller] {
        pull->setDragging(scroller->dragging());
    });
    QObject::connect(scroller, &PlatformScroller::scrollingChanged, pull, [pull, scroller] {
        pull->setScrolling(scroller->scrolling());
    });
    QObject::connect(pull, &RefreshPull::statusChanged, scroller, [pull, scroller] {
        scroller->setStretchAtStart(pull->allowsStretch());
    });
    pull->setDragging(false);
}

// The scrollers for the Flickables under item, inner ones first: a scroller follows a
// touch through an event filter, and the filters run in the order the scrollers were
// made. A list inside a scrolled page is marked pressAtOnce for the page's scroller, which
// then leaves a press there to the list's scroller below it; the list's scroller, first
// in that order, wins the vertical drag and keeps the touch, and the page's scroller
// leaves it, as the original's inner Scrollable takes the drag in its area. Returns how
// many scrollers were made.
int attachTree(QQuickItem *item)
{
    if (qobject_cast<PlatformScroller *>(item))
        return 0;
    int made = 0;
    const QList<QQuickItem *> children = item->childItems();
    for (QQuickItem *child : children)
        made += attachTree(child);
    if (hasOwnDrag(item))
        markPressAtOnce(item);
    if (isFlickable(item) && !adoptsChildren(item) && !scrollerOf(item)) {
        if (insideFlickable(item))
            markPressAtOnce(item);
        auto *scroller = new PlatformScroller;
        scroller->setParent(item);
        // the target first: the scroller lies over it then, in its window, which the
        // pressThrough mode needs for its event filter
        scroller->setTarget(item);
        scroller->setPressThrough(true);
        // Content that fits: a ListView or GridView can be dragged all the same, a plain
        // Flickable cannot. That is the original's rule: ListView, GridView and
        // CustomScrollView bring AlwaysScrollableScrollPhysics when nothing else is given
        // (flutter 3.47.9: widgets/scroll_view.dart), SingleChildScrollView, which the
        // gallery's Flickables stand for, does not (scroll_physics.dart:218-224)
        scroller->setAlwaysScrollable(item->inherits("QQuickItemView"));
        ++made;
    }
    return made;
}

// The type of the item as the gallery names it: the QML type without the engine's suffix
QString typeName(const QQuickItem *item)
{
    const QString name = QString::fromLatin1(item->metaObject()->className());
    const qsizetype suffix = name.indexOf(QLatin1String("_QMLTYPE_"));
    return suffix < 0 ? name : name.left(suffix);
}

void report(int made, const QString &where)
{
    qInfo().noquote() << "GalleryScrollers:" << made << (made == 1 ? "scroller" : "scrollers")
                      << "on" << where;
}

} // namespace

GalleryScrollers::GalleryScrollers(QObject *parent) : QObject(parent) { }

void GalleryScrollers::prepareApplication()
{
    // Qt Quick merges touch moves until the next frame; PlatformScroller needs every
    // event's delta and timestamp (README of qt-native-extras)
    qputenv("QML_NO_TOUCH_COMPRESSION", "1");
}

void GalleryScrollers::attach(QQuickItem *root)
{
    if (!root)
        return;
    report(attachTree(root), typeName(root));
    attachPulls(root);
    // The window's overlay: a popup's item becomes its child when the popup opens, with
    // the popup's Flickables in it (a menu's list, a sheet's list)
    if (root->inherits("QQuickOverlay") && !root->property(watchedProperty).toBool()) {
        root->setProperty(watchedProperty, true);
        connect(root, &QQuickItem::childrenChanged, this, [root] {
            const int made = attachTree(root);
            if (made > 0)
                report(made, QStringLiteral("a popup"));
        });
    }
}

} // namespace Gallery
