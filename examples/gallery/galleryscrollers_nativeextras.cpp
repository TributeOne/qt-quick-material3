// SPDX-License-Identifier: BSD-3-Clause
// GalleryScrollers (galleryscrollers.h) of a gallery built with MATERIAL3_GALLERY_NATIVEEXTRAS
// (docs/decisions/0020): every Flickable of a page or a popup, but a menu's list
// (adoptsChildren()), gets a PlatformScroller of the project qt-native-extras (its module
// NativeExtras.Physics), which scrolls with the original's scroll physics, so the gallery
// scrolls as the counter gallery does (tools/gallery_reference). The pages stay as they
// are: the scrollers are added to them from here, and nothing in the gallery's QML imports
// the other project. The pages of a TabBarView turn with its PageScroller, and a RefreshIndicator
// hears from the scroller of its list. The window gets the system's edit menu and loupe of a
// selection (NativeExtras.Text) as the style's Theme.selectionMenu and Theme.selectionLoupe.
#include "galleryscrollers.h"

#include "pagescroller.h"
#include "platformscroller.h"
#include "popupmenu.h"
#include "texteditmenu.h"
#include "textloupe.h"

#include "carousel/carouselflow.h"
#include "refreshindicator/refreshpull.h"
#include "tabs/tabpages.h"
#include "tabs/tabstrip.h"
#include "theme/theme.h"

#include <QtCore/QByteArray>
#include <QtCore/QDebug>
#include <QtCore/QLatin1String>
#include <QtCore/QString>
#include <QtCore/QPointer>
#include <QtCore/QSignalMapper>
#include <QtCore/QVariantList>
#include <QtGui/QGuiApplication>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>

#include <utility>

namespace Gallery {

namespace {

using Material3::CarouselFlow;
using Material3::RefreshPull;
using Material3::TabPages;
using NativeExtras::PageScroller;
using NativeExtras::PlatformScroller;
using NativeExtras::PlatformScrollerAttached;
using NativeExtras::PopupMenu;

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

// The view whose pages the Flickable moves (TabBarView.qml), else null
TabPages *pagesIn(const QQuickItem *flickable)
{
    for (QQuickItem *parent = flickable->parentItem(); parent; parent = parent->parentItem()) {
        auto *pages = qobject_cast<TabPages *>(parent);
        if (pages || !qobject_cast<PageScroller *>(parent))
            return pages && pages->view() == flickable ? pages : nullptr;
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
        if (isFlickable(parent) && !pagesIn(parent))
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

int attachTree(QQuickItem *item);

// What an app writes in QML around a TabBarView (docs/components.md), made here for one that is
// there already: the pages turn with a PageScroller, which the view is told of. It lies between the
// view and its Flickable, whose anchors follow the new parent.
void attachPages(TabPages *pages)
{
    QQuickItem *flickable = pages->view();
    auto *scroller = new PageScroller;
    scroller->setParent(pages);
    scroller->setParentItem(pages);
    const auto resize = [pages, scroller] { scroller->setSize(pages->size()); };
    QObject::connect(pages, &QQuickItem::widthChanged, scroller, resize);
    QObject::connect(pages, &QQuickItem::heightChanged, scroller, resize);
    resize();
    flickable->setParentItem(scroller);
    scroller->setTarget(flickable);
    QObject::connect(scroller, &PageScroller::draggingChanged, pages, [pages, scroller] {
        pages->setDragging(scroller->dragging());
    });
    QObject::connect(scroller, &PageScroller::movingChanged, pages, [pages, scroller] {
        pages->setMoving(scroller->moving());
    });
    pages->setMoving(false);
    QObject::connect(pages, &TabPages::pagesTaken, scroller, [pages, scroller] {
        scroller->goTo(pages->strip()->position().index, 0);
    });
    // A page that a Loader makes late: its lists get their scrollers once it is there
    const QList<QQuickItem *> items = pages->row()->childItems();
    for (QQuickItem *page : items) {
        QObject::connect(page, &QQuickItem::childrenChanged, page, [page] { attachTree(page); },
                         Qt::QueuedConnection);
    }
}

// The same for a RefreshIndicator over a list that has a scroller by now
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

// Tells a CarouselView what its scroller does, so that it comes to rest on an item only after the
// scroller has (CarouselView.qml). A place the carousel goes to itself the scroller finds in the
// Flickable, and lets go.
void attachCarousel(CarouselFlow *carousel, PlatformScroller *scroller)
{
    QObject::connect(scroller, &PlatformScroller::draggingChanged, carousel, [carousel, scroller] {
        carousel->setDragging(scroller->dragging());
    });
    QObject::connect(scroller, &PlatformScroller::scrollingChanged, carousel, [carousel, scroller] {
        carousel->setMoving(scroller->scrolling());
    });
    carousel->setDragging(false);
    carousel->setMoving(false);
}

// Tells a SliverAppBar over the list when its scroller scrolls, which the Flickable does not know
// of: only then a floating bar comes back and snaps (SliverAppBar.scrolling). The bar is in a child
// of its list; its type is QML's, so it is found by its properties.
void attachBars(QQuickItem *flickable, PlatformScroller *scroller)
{
    QList<QQuickItem *> bars;
    const QList<QQuickItem *> children = flickable->childItems();
    for (const QQuickItem *child : children)
        bars += child->childItems();
    for (QQuickItem *bar : std::as_const(bars)) {
        if (bar->metaObject()->indexOfProperty("scrolling") < 0
            || bar->property("scrollTarget").value<QQuickItem *>() != flickable) {
            continue;
        }
        const auto tell = [bar, scroller] { bar->setProperty("scrolling", scroller->scrolling()); };
        QObject::connect(scroller, &PlatformScroller::scrollingChanged, bar, tell);
        tell();
    }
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
    if (TabPages *pages = isFlickable(item) ? pagesIn(item) : nullptr) {
        if (item->parentItem() == pages) {
            attachPages(pages);
            ++made;
        }
        return made;
    }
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
        // The scroller scrolls up and down: a row of items keeps the drag of its Flickable
        auto *carousel = qobject_cast<CarouselFlow *>(item->parentItem());
        if (carousel && carousel->property("orientation").toInt() == Qt::Vertical)
            attachCarousel(carousel, scroller);
        attachBars(item, scroller);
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

// The context menu of a selection on macOS as the system's NSMenu: Theme.selectionMenu's calls
// (theme/theme.h), made with the toolkit's PopupMenu, which opens a Menu of the style natively
// (docs/decisions/0022). The labels are the system's English ones for the actions.
class NativeSelectionMenu : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool supported READ supported CONSTANT FINAL)

public:
    explicit NativeSelectionMenu(QObject *parent) : QObject(parent)
    {
        connect(&m_mapper, &QSignalMapper::mappedString, this,
                [this](const QString &action) { emit triggered(action, QString()); });
    }

    static bool supported() { return PopupMenu::nativeAvailable(); }

    Q_INVOKABLE bool show(QQuickItem *item, const QRectF &rect, const QVariantList &actions,
                          const QString &text)
    {
        Q_UNUSED(rect);
        Q_UNUSED(text);
        QQmlEngine *engine = item ? qmlEngine(item) : nullptr;
        if (!engine || actions.isEmpty())
            return false;
        hide();
        QQmlComponent menuComponent(engine);
        menuComponent.setData("import QtQuick.Controls\nMenu {}", QUrl());
        QObject *menu = menuComponent.create();
        if (!menu)
            return false;
        menu->setParent(this);
        m_menu = menu;
        QQmlComponent itemComponent(engine);
        itemComponent.setData("import QtQuick.Controls\nMenuItem {}", QUrl());
        for (const QVariant &action : actions) {
            const QString name = action.toString();
            auto *entry = qobject_cast<QQuickItem *>(itemComponent.create());
            if (!entry)
                continue;
            entry->setProperty("text", label(name));
            connect(entry, SIGNAL(triggered()), &m_mapper, SLOT(map()));
            m_mapper.setMapping(entry, name);
            QMetaObject::invokeMethod(menu, "addItem", Q_ARG(QQuickItem *, entry));
        }
        connect(menu, SIGNAL(closed()), this, SLOT(menuClosed()));
        m_popup.setMenu(menu);
        m_popup.setBackend(PopupMenu::Native);
        // at the mouse, where the secondary click was
        m_popup.popup(nullptr);
        return true;
    }

    Q_INVOKABLE void hide()
    {
        if (m_menu)
            QMetaObject::invokeMethod(m_menu, "close");
    }

signals:
    void triggered(const QString &action, const QString &text);
    void closed();

private slots:
    void menuClosed()
    {
        emit closed();
        if (m_menu)
            m_menu->deleteLater();
    }

private:
    static QString label(const QString &action)
    {
        if (action == QLatin1String("cut"))
            return QStringLiteral("Cut");
        if (action == QLatin1String("copy"))
            return QStringLiteral("Copy");
        if (action == QLatin1String("paste"))
            return QStringLiteral("Paste");
        if (action == QLatin1String("selectAll"))
            return QStringLiteral("Select All");
        if (action == QLatin1String("share"))
            return QStringLiteral("Share...");
        return action;
    }

    PopupMenu m_popup;
    QPointer<QObject> m_menu;
    QSignalMapper m_mapper;
};

} // namespace

void GalleryScrollers::attachSelectionTools(QQuickWindow *window)
{
    if (!window)
        return;
    // The window's Theme, which every item in it follows (theme/theme.h). The tools are the
    // window's children and go with it; the style calls them by name.
    auto *theme = qobject_cast<Material3::Theme *>(
            qmlAttachedPropertiesObject<Material3::Theme>(window, true));
    if (!theme || theme->selectionMenu())
        return;
    // macOS: the context menu as NSMenu (the toolkit's PopupMenu); iOS: the edit menu and the
    // loupe of UIKit
    if (QGuiApplication::platformName() == QLatin1String("cocoa")) {
        theme->setSelectionMenu(new NativeSelectionMenu(window));
        return;
    }
    theme->setSelectionMenu(new NativeExtras::TextEditMenu(window));
    theme->setSelectionLoupe(new NativeExtras::TextLoupe(window));
}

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

#include "galleryscrollers_nativeextras.moc"
