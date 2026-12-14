// SPDX-License-Identifier: BSD-3-Clause

#include "walk.h"

#include <QtCore/QDir>
#include <QtCore/QPointer>
#include <QtCore/QRegularExpression>
#include <QtCore/QTextStream>
#include <QtGui/QPointingDevice>
#include <QtQml/QJSValue>
#include <QtQml/QQmlComponent>
#include <QtQuick/QQuickItem>
#include <QtTest/QTest>

using namespace Qt::StringLiterals;

namespace {

// By then every fade and every movement that ends has ended
constexpr int settleMs = 1500;

QPointF centerOf(const QQuickItem *item)
{
    return item->mapToScene(QPointF(item->width() / 2, item->height() / 2));
}

bool hasSignal(const QObject *object, const char *signal)
{
    return object->metaObject()->indexOfSignal(signal) >= 0;
}

// Buttons of every sort, tiles and menu items click, sliders move, text fields have a cursor
bool isControl(const QQuickItem *item)
{
    return hasSignal(item, "clicked()") || hasSignal(item, "moved()")
            || item->property("cursorVisible").isValid();
}

void collectControls(QQuickItem *item, QList<QPointer<QQuickItem>> *controls)
{
    if (!item->isVisible() || !item->isEnabled())
        return;
    if (isControl(item))
        controls->append(item);
    const QList<QQuickItem *> children = item->childItems();
    for (QQuickItem *child : children)
        collectControls(child, controls);
}

// Scrolls the views around the item so that its center is in their middle
void reveal(QQuickItem *item)
{
    for (QQuickItem *view = item->parentItem(); view; view = view->parentItem()) {
        for (const bool vertical : { true, false }) {
            const char *position = vertical ? "contentY" : "contentX";
            const QVariant extent = view->property(vertical ? "contentHeight" : "contentWidth");
            if (!view->property(position).isValid() || !extent.isValid())
                continue;
            const QPointF center =
                    item->mapToItem(view, QPointF(item->width() / 2, item->height() / 2));
            const double length = vertical ? view->height() : view->width();
            const double moved = view->property(position).toDouble()
                    + (vertical ? center.y() : center.x()) - length / 2;
            const double end = qMax(0.0, extent.toDouble() - length);
            view->setProperty(position, qBound(0.0, moved, end));
        }
    }
}

// The item of the window that holds its popups: the top one of its children while one is open
QQuickItem *openPopup(QQuickWindow *window)
{
    const QList<QQuickItem *> children = window->contentItem()->childItems();
    for (QQuickItem *child : children) {
        if (!child->inherits("QQuickOverlay") || !child->isVisible())
            continue;
        const QList<QQuickItem *> popups = child->childItems();
        for (auto popup = popups.crbegin(); popup != popups.crend(); ++popup) {
            if ((*popup)->isVisible())
                return *popup;
        }
    }
    return nullptr;
}

QSet<PipelineLog::Id> asked()
{
    const QList<PipelineLog::Id> ids = PipelineLog::take().keys();
    return { ids.cbegin(), ids.cend() };
}

} // namespace

Walk::Walk(int samples, const QString &pictures, StepDriver *driver)
    : m_samples(samples),
      m_pictures(pictures),
      m_driver(driver),
      m_touchScreen(QTest::createTouchDevice())
{
}

Walk::~Walk()
{
    delete m_touchScreen;
}

bool Walk::failed(const QString &what)
{
    QTextStream(stderr) << "material3_pipelines: " << what << Qt::endl;
    return false;
}

void Walk::keep(Stage *stage, const QString &name)
{
    if (m_pictures.isEmpty())
        return;
    const QString file = QString(name).replace(u'/', u'_') + ".png"_L1;
    if (!stage->picture().save(QDir(m_pictures).filePath(file)))
        failed(u"cannot write %1"_s.arg(file));
}

std::unique_ptr<Stage> Walk::stage(QSize size, const QString &platform, const QString &theme)
{
    auto stage = std::make_unique<Stage>(size, m_samples, m_driver, m_touchScreen);
    if (!stage->isValid()) {
        failed(u"Qt Quick could not start with Metal"_s);
        return {};
    }
    QQmlComponent component(&m_engine);
    component.loadFromModule("Material3Pipelines", "StageTheme");
    const std::unique_ptr<QObject> themed(component.createWithInitialProperties({
            { u"window"_s, QVariant::fromValue<QObject *>(stage->window()) },
            { u"platform"_s, platform },
            { u"dark"_s, theme == "dark"_L1 },
    }));
    if (!themed) {
        failed(component.errorString());
        return {};
    }
    return stage;
}

void Walk::record(Stage *stage, const QString &part, const QString &where,
                  const std::function<void()> &rest)
{
    PipelineLog::take();
    Drawing drawing { part, where, {}, {} };
    stage->draw();
    drawing.atOnce = asked();
    rest();
    drawing.later = asked() - drawing.atOnce;
    m_drawings.append(drawing);
}

bool Walk::basics()
{
    const std::unique_ptr<Stage> stage = this->stage(QSize(200, 200), u"macos"_s, u"light"_s);
    if (!stage)
        return false;
    QQmlComponent component(&m_engine);
    component.setData("import QtQuick\nimport Material3\n"
                      "Column {\n"
                      "    Text { text: \"Text\" }\n"
                      "    Icon { name: \"settings\" }\n"
                      "    Rectangle { width: 40; height: 40; color: \"red\" }\n"
                      "    Rectangle { width: 40; height: 40; radius: 8; color: \"blue\" }\n"
                      "}\n",
                      QUrl());
    const std::unique_ptr<QObject> object(component.create());
    auto *item = qobject_cast<QQuickItem *>(object.get());
    if (!item)
        return failed(component.errorString());
    item->setParentItem(stage->window()->contentItem());
    record(stage.get(), u"basics"_s, u"text, an icon, rectangles"_s, [] { });
    return true;
}

bool Walk::warmup()
{
    for (const QColor &color : { QColor(Qt::white), QColor(Qt::black) }) {
        const std::unique_ptr<Stage> stage = this->stage(QSize(200, 200), u"macos"_s, u"light"_s);
        if (!stage)
            return false;
        stage->window()->setColor(color);
        QQmlComponent component(&m_engine);
        component.setData("import QtQuick\nimport Material3\nItem { ShaderWarmup { } }", QUrl());
        const std::unique_ptr<QObject> object(component.create());
        auto *item = qobject_cast<QQuickItem *>(object.get());
        if (!item)
            return failed(component.errorString());
        item->setParentItem(stage->window()->contentItem());
        record(stage.get(), u"ShaderWarmup"_s, u"ShaderWarmup on "_s + color.name(), [] { });
        const QImage picture = stage->picture();
        for (int y = 0; y < picture.height(); ++y) {
            for (int x = 0; x < picture.width(); ++x) {
                if (picture.pixelColor(x, y) != color)
                    return failed(u"ShaderWarmup is to be seen at %1, %2"_s.arg(x).arg(y));
            }
        }
    }
    return true;
}

bool Walk::scene(const SceneEntry &entry, const QString &file, const QString &state,
                 const QString &platform, const QString &theme)
{
    const std::unique_ptr<Stage> stage = this->stage(entry.size, platform, theme);
    if (!stage)
        return false;
    QQmlComponent component(&m_engine, QUrl::fromLocalFile(file));
    const std::unique_ptr<QObject> object(component.createWithInitialProperties({
            { u"parent"_s, QVariant::fromValue(stage->window()->contentItem()) },
            { u"width"_s, entry.size.width() },
            { u"height"_s, entry.size.height() },
            { u"sceneState"_s, state },
            { u"platform"_s, platform },
            { u"theme"_s, theme },
    }));
    auto *scene = qobject_cast<QQuickItem *>(object.get());
    if (!scene)
        return failed(component.errorString());

    // The states as tools/compare/capture/src/capturer.cpp puts a scene into them
    static const QRegularExpression timed(u"^(.+)-(\\d{4})$"_s);
    const QRegularExpressionMatch time = timed.match(state);
    const bool pressed = time.captured(1) == "pressed"_L1;
    const bool released = time.captured(1) == "released"_L1;
    const bool hovered = state == "hovered"_L1 || state == "hovered_focused"_L1;
    const bool focused = state == "focused"_L1 || state == "hovered_focused"_L1;
    bool complete = true;
    const QString where = u"%1 %2 %3 %4"_s.arg(entry.id, state, platform, theme);
    record(stage.get(), entry.id.section(u'/', 0, 0), where, [&] {
               const auto *target = scene->property("target").value<QQuickItem *>();
               if ((pressed || released || hovered || focused) && !target) {
                   complete = failed(u"%1: %2 needs the scene's target"_s.arg(entry.id, state));
                   return;
               }
               if (focused) {
                   const_cast<QQuickItem *>(target)->forceActiveFocus(Qt::TabFocusReason);
                   if (!target->hasActiveFocus())
                       complete = failed(u"%1: the target has no active focus"_s.arg(entry.id));
               }
               if (hovered)
                   stage->hover(centerOf(target));
               if (pressed || released) {
                   QVariant point = scene->property("pressPoint");
                   if (point.metaType() == QMetaType::fromType<QJSValue>())
                       point = point.value<QJSValue>().toVariant();
                   stage->press(point.isNull() ? centerOf(target)
                                               : target->mapToScene(point.toPointF()));
                   if (released) {
                       stage->advance(200);
                       stage->release();
                   }
               }
               if (time.hasMatch())
                   stage->advance(time.captured(2).toInt());
               else
                   stage->advance(settleMs);
               keep(stage.get(), where);
               stage->release();
               stage->advance(settleMs);
               if (const auto *item = scene->property("pointerTarget").value<QQuickItem *>()) {
                   stage->hover(centerOf(item));
                   stage->advance(settleMs);
               }
               stage->leave();
               stage->advance(settleMs);
           });
    return complete;
}

void Walk::exercise(Stage *stage, QQuickItem *control)
{
    const QPointer<QQuickItem> item(control);
    reveal(item);
    stage->advance(50);
    if (!item)
        return;
    stage->hover(centerOf(item));
    stage->advance(200);
    stage->leave();
    if (!item)
        return;
    item->forceActiveFocus(Qt::TabFocusReason);
    stage->advance(200);
    if (!item)
        return;
    if (item->property("cursorVisible").isValid()) {
        stage->key(Qt::Key_A, u"a"_s);
        QMetaObject::invokeMethod(item, "selectAll");
        stage->advance(200);
        QMetaObject::invokeMethod(item, "deselect");
    }
    if (!item)
        return;
    const QPointF center = centerOf(item);
    stage->press(center);
    stage->advance(150);
    if (item && hasSignal(item, "moved()"))
        stage->move(center + QPointF(24, 0));
    stage->advance(150);
    stage->release();
    stage->advance(500);
}

QStringList Walk::pageTitles()
{
    QQmlComponent component(&m_engine);
    component.loadFromModule("Material3PipelinesGallery", "GalleryStage");
    const std::unique_ptr<QObject> gallery(component.create());
    if (!gallery)
        failed(component.errorString());
    return gallery ? gallery->property("titles").toStringList() : QStringList();
}

bool Walk::page(int index, const QString &platform, const QString &theme)
{
    const std::unique_ptr<Stage> stage = this->stage(QSize(400, 720), platform, theme);
    if (!stage)
        return false;
    QQmlComponent component(&m_engine);
    component.loadFromModule("Material3PipelinesGallery", "GalleryStage");
    const std::unique_ptr<QObject> object(component.createWithInitialProperties({
            { u"parent"_s, QVariant::fromValue(stage->window()->contentItem()) },
    }));
    auto *gallery = qobject_cast<QQuickItem *>(object.get());
    if (!gallery)
        return failed(component.errorString());
    const QString title = gallery->property("titles").toStringList().value(index);
    const QString where = u"gallery: %1 %2 %3"_s.arg(title, platform, theme);
    record(stage.get(), u"gallery: "_s + title, where, [&] {
               QMetaObject::invokeMethod(gallery, "open", index);
               stage->advance(settleMs);
               // a finger pulls the page down and lets it go: scroll bars, a refresh
               const QPointF middle(200, 300);
               stage->press(middle);
               for (int y = 0; y <= 240; y += 12) {
                   stage->move(middle + QPointF(0, y));
                   stage->advance(16);
               }
               stage->release();
               stage->advance(settleMs);
               // the page's own first; the back button of its bar comes last and leaves the page
               QList<QPointer<QQuickItem>> controls;
               collectControls(gallery, &controls);
               for (const QPointer<QQuickItem> &control : std::as_const(controls)) {
                   if (!control)
                       continue;
                   exercise(stage.get(), control);
                   keep(stage.get(), u"%1 %2"_s.arg(where).arg(controls.indexOf(control)));
                   if (QQuickItem *popup = openPopup(stage->window())) {
                       QList<QPointer<QQuickItem>> inside;
                       collectControls(popup, &inside);
                       if (!inside.isEmpty() && inside.first())
                           exercise(stage.get(), inside.first());
                       // a menu inside a sheet takes the first, the sheet the second
                       for (int i = 0; i < 3 && openPopup(stage->window()); ++i) {
                           stage->key(Qt::Key_Escape);
                           stage->advance(500);
                       }
                   }
               }
           });
    return true;
}
