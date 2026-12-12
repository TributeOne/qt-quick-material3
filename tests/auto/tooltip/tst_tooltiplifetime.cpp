// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "tooltip/tooltipmotion.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QPointingDevice>

using Material3::TooltipMotion;

// What a Tooltip does when its page goes away under the pointer: a page is destroyed while
// a mouse rests on the target, while a finger is on it and after it was lifted, at once
// and by the event loop, and the pointer goes on over what is left. A tooltip that is
// destroyed while its target stays, and a target that is destroyed while its tooltip
// stays, leave the rest working. Most of it asserts little: it is there to be run with the
// address sanitizer, which tells an access to what is gone.
class tst_TooltipLifetime : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void pageGoes_data();
    void pageGoes();
    void tooltipGoesFirst_data();
    void tooltipGoesFirst();
    void targetGoesFirst_data();
    void targetGoesFirst();
    void buttonGoes_data();
    void buttonGoes();

private:
    QPointingDevice *m_touch = nullptr;
};

// Two pages: the first one goes. The icon button has a tooltip of its own, with a button
// that holds the grab of a press; the plain item has none; "far" declares a tooltip for a
// target elsewhere on the page.
static const QByteArray sceneQml =
        "Item { width: 360; height: 240\n"
        "Theme.platform: Theme.IOS\n"
        "Item { objectName: \"page\"; anchors.fill: parent\n"
        "IconButton { objectName: \"button\"; x: 160; y: 30; icon.name: \"settings\"\n"
        "tooltip: \"Settings\" }\n"
        "Item { objectName: \"plain\"; x: 40; y: 30; width: 40; height: 40\n"
        "Tooltip { objectName: \"tooltip\"; message: \"Plain\" } }\n"
        "}\n"
        "Item { objectName: \"holder\"; width: 1; height: 1\n"
        "Tooltip { objectName: \"farTooltip\"; message: \"Far\"; target: farTarget } }\n"
        "Item { id: farTarget; objectName: \"farTarget\"; x: 280; y: 30; width: 40; height: 40 }\n"
        "IconButton { objectName: \"other\"; x: 160; y: 150; icon.name: \"info\"\n"
        "tooltip: \"Info\" }\n"
        "}";

static QPoint centerOf(QQuickItem *item)
{
    return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
}

enum Moment { Entered, Shown, FingerDown, LongPressed, Lifted };

// Brings the pointer of the moment to the point; the tooltip there is in the state then
static void reach(SteppedScene &scene, QPointingDevice *touch, int moment, QPoint at)
{
    QQuickWindow *window = scene.root()->window();
    switch (moment) {
    case Entered:
    case Shown:
        QTest::mouseMove(window, QPoint(350, 235));
        QTest::mouseMove(window, at);
        scene.step(0);
        scene.step(moment == Shown ? TooltipMotion::fadeInDuration : 40);
        break;
    case FingerDown:
    case LongPressed:
    case Lifted:
        QTest::touchEvent(window, touch).press(0, at, window);
        scene.step(0);
        scene.step(100);
        if (moment == FingerDown)
            break;
        scene.step(TooltipMotion::longPressTimeout);
        scene.step(0);
        scene.step(TooltipMotion::fadeInDuration);
        if (moment == Lifted) {
            QTest::touchEvent(window, touch).release(0, at, window);
            scene.step(0);
            scene.step(200);
        }
        break;
    }
}

// The pointer goes on from there, and the times of every wait pass
static void leave(SteppedScene &scene, QPointingDevice *touch, int moment, QPoint at)
{
    QQuickWindow *window = scene.root()->window();
    if (moment == FingerDown || moment == LongPressed) {
        QTest::touchEvent(window, touch).move(0, at + QPoint(3, 3), window);
        scene.step(16);
        QTest::touchEvent(window, touch).release(0, at + QPoint(3, 3), window);
    } else {
        QTest::mouseMove(window, at + QPoint(2, 2));
        scene.step(16);
        QTest::mouseMove(window, QPoint(350, 235));
    }
    scene.step(0);
    scene.step(TooltipMotion::longPressTimeout);
    scene.step(TooltipMotion::showDuration);
    scene.step(TooltipMotion::fadeOutDuration);
}

static void addMoments()
{
    QTest::addColumn<int>("moment");
    QTest::addColumn<bool>("atOnce");
    const std::pair<const char *, int> moments[] = { { "mouse entered", Entered },
                                                     { "mouse, shown", Shown },
                                                     { "finger down", FingerDown },
                                                     { "long press", LongPressed },
                                                     { "finger lifted", Lifted } };
    for (const auto &[name, moment] : moments) {
        QTest::addRow("%s, at once", name) << moment << true;
        QTest::addRow("%s, later", name) << moment << false;
    }
}

static void destroy(QObject *object, bool atOnce)
{
    if (atOnce)
        delete object;
    else
        object->deleteLater();
}

// deleteLater() is carried out by the event loop, or here
static void finishDestroying(SteppedScene &scene)
{
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    scene.step(0);
}

// The tooltip of what is left still works
static void verifyOtherWorks(SteppedScene &scene)
{
    auto *other = scene.find(QStringLiteral("other"));
    QVERIFY(other);
    QQuickWindow *window = scene.root()->window();
    QTest::mouseMove(window, QPoint(350, 235));
    scene.step(0);
    QTest::mouseMove(window, centerOf(other));
    scene.step(0);
    scene.step(TooltipMotion::fadeInDuration);
    QObject *shown = nullptr;
    const QList<QObject *> inside = other->findChildren<QObject *>();
    for (QObject *object : inside) {
        if (object->inherits("QQuickPopup") && object->property("visible").toBool())
            shown = object;
    }
    QVERIFY(shown);
    QCOMPARE(shown->property("message").toString(), QStringLiteral("Info"));
}

void tst_TooltipLifetime::initTestCase()
{
    m_touch = QTest::createTouchDevice();
}

void tst_TooltipLifetime::pageGoes_data()
{
    addMoments();
}

void tst_TooltipLifetime::pageGoes()
{
    QFETCH(int, moment);
    QFETCH(bool, atOnce);
    for (const char *name : { "button", "plain" }) {
        SteppedScene scene(sceneQml);
        QVERIFY(scene.isValid());
        QQuickItem *target = scene.find(QString::fromLatin1(name));
        QVERIFY(target);
        const QPoint at = centerOf(target);
        reach(scene, m_touch, moment, at);
        QPointer<QQuickItem> page = scene.find(QStringLiteral("page"));
        destroy(page, atOnce);
        finishDestroying(scene);
        QVERIFY(!page);
        leave(scene, m_touch, moment, at);
        verifyOtherWorks(scene);
        if (QTest::currentTestFailed())
            return;
    }
}

void tst_TooltipLifetime::tooltipGoesFirst_data()
{
    addMoments();
}

// The tooltip is declared in an item that goes, its target stays: the target holds the
// watchers that followed the mouse
void tst_TooltipLifetime::tooltipGoesFirst()
{
    QFETCH(int, moment);
    QFETCH(bool, atOnce);
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    const QPoint at = centerOf(scene.find(QStringLiteral("farTarget")));
    reach(scene, m_touch, moment, at);
    QPointer<QObject> tooltip = scene.find<QObject>(QStringLiteral("farTooltip"));
    QVERIFY(tooltip);
    destroy(scene.find(QStringLiteral("holder")), atOnce);
    finishDestroying(scene);
    QVERIFY(!tooltip);
    leave(scene, m_touch, moment, at);
    verifyOtherWorks(scene);
}

void tst_TooltipLifetime::targetGoesFirst_data()
{
    addMoments();
}

// The target goes, the tooltip that is declared elsewhere stays, without a target
void tst_TooltipLifetime::targetGoesFirst()
{
    QFETCH(int, moment);
    QFETCH(bool, atOnce);
    SteppedScene scene(sceneQml);
    QVERIFY(scene.isValid());
    QPointer<QQuickItem> target = scene.find(QStringLiteral("farTarget"));
    const QPoint at = centerOf(target);
    reach(scene, m_touch, moment, at);
    destroy(target, atOnce);
    finishDestroying(scene);
    QVERIFY(!target);
    leave(scene, m_touch, moment, at);
    QObject *tooltip = scene.find<QObject>(QStringLiteral("farTooltip"));
    QVERIFY(tooltip);
    QVERIFY(!tooltip->property("visible").toBool());
    verifyOtherWorks(scene);
}

void tst_TooltipLifetime::buttonGoes_data()
{
    addMoments();
}

// A button whose tooltip is made by the pointer that is on it, and goes with it
void tst_TooltipLifetime::buttonGoes()
{
    QFETCH(int, moment);
    QFETCH(bool, atOnce);
    SteppedScene scene(QByteArray("Item { id: scene; width: 360; height: 240\n"
                                  "IconButton { objectName: \"button\"; x: 100; y: 60\n"
                                  "icon.name: \"add\"; tooltip: \"Add\" } }"));
    QVERIFY(scene.isValid());
    QPointer<QQuickItem> button = scene.find(QStringLiteral("button"));
    QVERIFY(button);
    const QPoint at = centerOf(button);
    reach(scene, m_touch, moment, at);
    destroy(button, atOnce);
    finishDestroying(scene);
    QVERIFY(!button);
    leave(scene, m_touch, moment, at);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_TooltipLifetime>(argc, argv);
}

#include "tst_tooltiplifetime.moc"
