// SPDX-License-Identifier: BSD-3-Clause
#include "steppedscene.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QPointingDevice>
#include <QtGui/QVector4D>

// A tap that is over before a frame was drawn: a list that waits whether a touch scrolls
// gives a control the press and the release in one moment, as the source's gesture arena
// does, and most taps in a list are that short. The ripple starts with the press and runs
// out whole all the same (ink_well.dart:1249-1276): it fades in within 75 ms, stays until
// 225 ms after the release and is gone after 375 (ink_ripple.dart:19-26, 198-205). The
// pressed highlight, whose fade turns back where it began, shows nothing (ink_well.dart:
// 1238, 1270-1276, ink_highlight.dart), nor does the reaction around a check box
// (flutter 3.47.9: widgets/toggleable.dart:228-259); its mark moves.
class tst_ShortTap : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void rippleRunsOut_data();
    void rippleRunsOut();
    void scrollTakesThePress_data();
    void scrollTakesThePress();
    void checkBoxChanges();

private:
    QPointingDevice *m_touch = nullptr;
};

void tst_ShortTap::initTestCase()
{
    m_touch = QTest::createTouchDevice();
    // the first window makes the application active, which a scene takes for a loss
    SteppedScene scene("Item { width: 10; height: 10 }");
    QVERIFY(scene.isValid());
    (void)QTest::qWaitFor([] {
        return QGuiApplication::applicationState() == Qt::ApplicationActive;
    }, 1000);
}

// The opacity of the strongest ripple at or in an item, as a share of its color's, and the
// highlight of the same moment
struct Ink
{
    qreal ripple = 0;
    qreal radius = 0;
    qreal highlight = 0;
};

static void collect(const QQuickItem *item, Ink *ink)
{
    for (const QObject *object : item->children()) {
        if (!object->inherits("Material3::InkFeatures"))
            continue;
        const auto ripple = object->property("ripple0").value<QVector4D>();
        if (ripple.w() > ink->ripple) {
            ink->ripple = ripple.w();
            ink->radius = ripple.z();
        }
        ink->highlight = qMax(ink->highlight, object->property("highlightOpacity").toReal());
    }
    const QList<QQuickItem *> children = item->childItems();
    for (const QQuickItem *child : children)
        collect(child, ink);
}

// The button in an item at a point of the scene
static QQuickItem *segmentAt(QQuickItem *item, QPointF scenePosition)
{
    const QList<QQuickItem *> children = item->childItems();
    for (QQuickItem *child : children) {
        if (child->property("down").isValid() && child->contains(child->mapFromScene(scenePosition)))
            return child;
        if (QQuickItem *found = segmentAt(child, scenePosition))
            return found;
    }
    return nullptr;
}

static Ink inkOf(const QQuickItem *item)
{
    Ink ink;
    collect(item, &ink);
    return ink;
}

static const std::pair<const char *, const char *> controls[] = {
    { "TextButton", "TextButton { text: \"Text\" }" },
    { "FilledButton", "FilledButton { text: \"Text\" }" },
    { "OutlinedButton", "OutlinedButton { text: \"Text\" }" },
    { "ElevatedButton", "ElevatedButton { text: \"Text\" }" },
    { "IconButton", "IconButton { icon.name: \"add\" }" },
    { "PopupMenuButton", "PopupMenuButton { }" },
    { "ListTile", "ListTile { width: 300; title: \"Text\" }" },
    { "ItemDelegate", "ItemDelegate { width: 300; text: \"Text\" }" },
    { "CheckboxListTile", "CheckboxListTile { width: 300; title: \"Text\" }" },
    { "SwitchListTile", "SwitchListTile { width: 300; title: \"Text\" }" },
    { "MenuItem", "MenuItem { width: 200; text: \"Text\" }" },
    { "SegmentedButton", "SegmentedButton { selected: [0]\n"
                         "ButtonSegment { label: \"One\" }\n"
                         "ButtonSegment { label: \"Two\" } }" },
    { "ActionChip", "ActionChip { text: \"Text\" }" },
    { "ChoiceChip", "ChoiceChip { text: \"Text\" }" },
    { "InputChip", "InputChip { text: \"Text\" }" },
    { "TabButton", "TabButton { width: 160; text: \"Text\" }" },
};

void tst_ShortTap::rippleRunsOut_data()
{
    QTest::addColumn<QByteArray>("control");
    QTest::addColumn<QString>("way");

    for (const auto &[name, qml] : controls) {
        for (const char *way : { "mouse", "finger" })
            QTest::addRow("%s, %s", name, way) << QByteArray(qml) << QString::fromLatin1(way);
    }
}

void tst_ShortTap::rippleRunsOut()
{
    QFETCH(QByteArray, control);
    QFETCH(QString, way);
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { width: 360; height: 240\n"
                       "Item { objectName: \"holder\"; x: 20; y: 20; width: 320; height: 100\n"
                       + control + " } }");
    QVERIFY(scene.isValid());
    QQuickItem *holder = scene.find(QStringLiteral("holder"));
    QVERIFY(holder && !holder->childItems().isEmpty());
    QQuickItem *item = holder->childItems().constFirst();
    const QPoint at = item->mapToScene({ 20, item->height() / 2 }).toPoint();
    QQuickWindow *window = scene.root()->window();
    QCOMPARE(inkOf(item).ripple, 0.0);

    if (way == QLatin1String("mouse")) {
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, at);
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, at);
    } else {
        QTest::touchEvent(window, m_touch).press(0, at, window);
        QTest::touchEvent(window, m_touch).release(0, at, window);
    }
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);

    QList<Ink> series;
    const int moments[] = { 15, 45, 75, 150, 225, 300, 360, 390 };
    int now = 0;
    for (int moment : moments) {
        scene.step(moment - now);
        now = moment;
        series.append(inkOf(item));
    }
    const qreal full = series.at(2).ripple;
    QVERIFY(full > 0.05);
    // the share of the alpha, which is counted in whole 255ths
    const qreal step = 1.01 / 255;
    const qreal shares[] = { 0.2, 0.6, 1, 1, 1, 0.5, 0.1, 0 };
    for (qsizetype i = 0; i < series.size(); ++i)
        QVERIFY2(qAbs(series.at(i).ripple - full * shares[i]) <= step,
                 qPrintable(QStringLiteral("%1 ms: %2 of %3").arg(moments[i])
                                    .arg(series.at(i).ripple).arg(full)));
    // it grows to its whole size
    QVERIFY(series.at(4).radius > 2.5 * series.at(0).radius);
}

void tst_ShortTap::scrollTakesThePress_data()
{
    QTest::addColumn<QByteArray>("control");
    QTest::addColumn<bool>("list");
    for (const auto &[name, qml] : controls) {
        QTest::addRow("%s, a list scrolls", name) << QByteArray(qml) << true;
        QTest::addRow("%s, the finger leaves it", name) << QByteArray(qml) << false;
    }
}

// The list begins to scroll under a finger that was on the control: the tap is canceled, and
// the ripple is gone after 75 ms (ink_well.dart:1285-1290, ink_ripple.dart:208-218),
// the pressed highlight within its 200. Qt tells that the button is no longer pressed before
// it tells that the press was canceled, and tells nothing more when the finger leaves the
// button, which is no tap either. The tile with a switch keeps Qt's pressed until the release;
// its ripple goes all the same.
void tst_ShortTap::scrollTakesThePress()
{
    QFETCH(QByteArray, control);
    QFETCH(bool, list);
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { width: 360; height: 240\n"
                       "Flickable { objectName: \"list\"; anchors.fill: parent; contentHeight: 1000\n"
                       + QByteArray(list ? "" : "interactive: false\n") +
                       "Item { objectName: \"holder\"; x: 20; y: 100; width: 320; height: 100\n"
                       + control + " } } }");
    QVERIFY(scene.isValid());
    QQuickItem *item = scene.find(QStringLiteral("holder"))->childItems().constFirst();
    const QPoint at = item->mapToScene({ 20, item->height() / 2 }).toPoint();
    QQuickWindow *window = scene.root()->window();
    // the button that is pressed: a segment for the segments
    if (!item->property("down").isValid())
        item = segmentAt(item, at);
    QVERIFY(item);

    QTest::touchEvent(window, m_touch).press(0, at, window);
    scene.step(0);
    scene.step(100);
    SKIP_IF_ACTIVATION_LOST(scene);
    const qreal held = inkOf(item).ripple;
    QVERIFY(held > 0.05);

    // Small steps in the list, until it has the finger. Qt Quick delivers the moves of a touch
    // together with the next frame, so the finger may have left a low button before that: then
    // the button lets go first, and the list takes the finger all the same.
    QObject *flickable = scene.find<QObject>(QStringLiteral("list"));
    QPoint now = at;
    const QObject *watched = list ? flickable : item;
    const char *property = list ? "dragging" : "down";
    const bool before = watched->property(property).toBool();
    for (int i = 0; i < 40 && watched->property(property).toBool() == before; ++i) {
        // a Flickable asks the time between the events
        QTest::qWait(10);
        now += list ? QPoint(0, i < 6 ? -3 : -1) : QPoint(0, -10);
        QTest::touchEvent(window, m_touch).move(0, now, window);
    }
    QCOMPARE(flickable->property("dragging").toBool(), list);
    if (list)
        QVERIFY(!item->property("down").toBool());
    scene.step(0);
    // the fade has its interval in the last 0.4 of the 75 ms: whole until 45, half at 60
    scene.step(45);
    QCOMPARE(inkOf(item).ripple, held);
    scene.step(15);
    const qreal fading = inkOf(item).ripple;
    QVERIFY2(qAbs(fading - held / 2) <= 1.01 / 255, qPrintable(QString::number(fading)));
    scene.step(15);
    QCOMPARE(inkOf(item).ripple, 0.0);
    scene.step(130);
    QCOMPARE(inkOf(item).highlight, 0.0);
    QTest::touchEvent(window, m_touch).release(0, now, window);
    scene.step(16);
}

// A check box has no ripple: its mark is what answers
void tst_ShortTap::checkBoxChanges()
{
    SteppedScene scene("import QtQuick.Controls\n"
                       "Item { width: 100; height: 100\n"
                       "CheckBox { objectName: \"box\" } }");
    QVERIFY(scene.isValid());
    QQuickItem *box = scene.find(QStringLiteral("box"));
    QQuickWindow *window = scene.root()->window();
    QTest::touchEvent(window, m_touch).press(0, QPoint(20, 20), window);
    QTest::touchEvent(window, m_touch).release(0, QPoint(20, 20), window);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(box->property("checked").toBool());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ShortTap>(argc, argv);
}

#include "tst_shorttap.moc"
