// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "ink/inkfeatures.h"

#include <QtGui/QPointingDevice>
#include <QtGui/QVector4D>
#include <QtQuick/QQuickWindow>

using Material3::InkFeatures;

// A button makes its state layers, its outline and its shadow when there is something of them
// to see: the first time shows, step by step, what every later one shows.
class tst_FirstNeed : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void nothingAtRest_data();
    void nothingAtRest();
    void first_data();
    void first();
    void outlineBelowTheInk();
};

enum class Need { Hover, HoverAndMouse, Finger, ShortTap, Focus, Space };
Q_DECLARE_METATYPE(Need)

static QByteArray scene(const QByteArray &button)
{
    return "Item { width: 240; height: 120\n" + button.trimmed().chopped(1)
            + "; objectName: \"button\"; x: 30; y: 30; property int taps: 0; onClicked: ++taps } }";
}

static QQuickItem *containerOf(const QQuickItem *button)
{
    return button->property("background").value<QQuickItem *>();
}

static QQuickItem *partOf(const QQuickItem *button, const char *name)
{
    return containerOf(button)->property(name).value<QQuickItem *>();
}

// What is seen of the container: a part that is not there shows what one without a color, an
// elevation or a state shows
static QVariantList shownBy(const QQuickItem *button)
{
    QVariantList values { containerOf(button)->property("color") };
    const QQuickItem *outline = partOf(button, "outline");
    const QColor color = outline ? outline->property("color").value<QColor>() : QColor();
    values << (color.alpha() > 0 ? QVariant(color) : QVariant(0));
    const QQuickItem *shadow = partOf(button, "shadow");
    values << (shadow ? shadow->property("elevation").toReal() : 0.0);
    QList<InkFeatures *> layers;
    if (const QQuickItem *ink = partOf(button, "ink"))
        layers = ink->findChildren<InkFeatures *>();
    for (int i = 0; i < 2; ++i) {
        const InkFeatures *layer = layers.value(i);
        if (layer && layer->isDrawn())
            values << layer->highlightOpacity() << layer->ripple0() << layer->ripple1();
        else
            values << 0 << 0 << 0;
    }
    return values;
}

void tst_FirstNeed::initTestCase()
{
    // the first window of the program loses its activation (steppedscene.h)
    SteppedScene first("Item { width: 100; height: 100 }");
    QVERIFY(first.isValid());
    QTest::qWait(50);
}

void tst_FirstNeed::nothingAtRest_data()
{
    QTest::addColumn<QByteArray>("button");
    QTest::addColumn<bool>("outline");
    QTest::addColumn<bool>("shadow");
    QTest::newRow("TextButton") << QByteArray("TextButton { text: \"Label\" }") << false << false;
    QTest::newRow("FilledButton") << QByteArray("FilledButton { text: \"Label\" }") << false
                                  << false;
    QTest::newRow("OutlinedButton")
            << QByteArray("OutlinedButton { text: \"Label\" }") << true << false;
    // the elevation 1 at rest (generated/elevated_button_defaults_m3.g.dart:80)
    QTest::newRow("ElevatedButton")
            << QByteArray("ElevatedButton { text: \"Label\" }") << false << true;
    QTest::newRow("IconButton") << QByteArray("IconButton { icon.name: \"add\" }") << false
                                << false;
    QTest::newRow("IconButton, outlined")
            << QByteArray("IconButton { icon.name: \"add\"; variant: IconButton.Outlined }") << true
            << false;
}

void tst_FirstNeed::nothingAtRest()
{
    QFETCH(QByteArray, button);
    QFETCH(bool, outline);
    QFETCH(bool, shadow);
    SteppedScene stage(scene(button));
    QVERIFY(stage.isValid());
    const auto *item = stage.find(QStringLiteral("button"));
    stage.step(300);
    QVERIFY(!partOf(item, "ink"));
    QCOMPARE(partOf(item, "outline") != nullptr, outline);
    QCOMPARE(partOf(item, "shadow") != nullptr, shadow);
    if (outline)
        QCOMPARE(partOf(item, "outline")->size(), containerOf(item)->size());
}

void tst_FirstNeed::first_data()
{
    QTest::addColumn<QByteArray>("button");
    QTest::addColumn<Need>("need");
    const std::pair<const char *, QByteArray> buttons[] = {
        { "FilledButton", "FilledButton { text: \"Label\" }" },
        { "OutlinedButton", "OutlinedButton { text: \"Label\" }" },
        { "ElevatedButton", "ElevatedButton { text: \"Label\" }" },
        // the press has a color of its own
        { "IconButton, outlined",
          "IconButton { icon.name: \"add\"; variant: IconButton.Outlined }" },
    };
    const std::pair<const char *, Need> needs[] = {
        { "hover", Need::Hover },
        { "hover and press", Need::HoverAndMouse },
        { "press of a finger", Need::Finger },
        { "press and release between two frames", Need::ShortTap },
        { "focus", Need::Focus },
        { "space", Need::Space },
    };
    for (const auto &[name, button] : buttons) {
        for (const auto &[what, need] : needs)
            QTest::addRow("%s, %s", name, what) << button << need;
    }
}

void tst_FirstNeed::first()
{
    QFETCH(QByteArray, button);
    QFETCH(Need, need);
    static QPointingDevice *touch = QTest::createTouchDevice();
    const QPoint away(2, 2);
    QList<QVariantList> frames[2];
    for (const bool before : { false, true }) {
        SteppedScene stage(scene(button));
        QVERIFY(stage.isValid());
        QQuickWindow *window = stage.root()->window();
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));
        auto *item = stage.find(QStringLiteral("button"));
        const QPoint at = item->mapToScene({ 14, item->height() / 2 - 4 }).toPoint();
        QTest::mouseMove(window, away);
        stage.step(0);
        if (before) {
            // all that can be there, and at rest again
            QTest::mouseMove(window, at);
            stage.step(0);
            stage.step(300);
            QVERIFY(partOf(item, "ink"));
            QTest::mouseMove(window, away);
            stage.step(0);
            stage.step(500);
            stage.step(0);
        }
        QCOMPARE(partOf(item, "ink") != nullptr, before);

        const auto record = [&](int milliseconds) {
            frames[before] << shownBy(item);
            stage.step(0);
            for (int time = 0; time < milliseconds; time += 10) {
                stage.step(10);
                frames[before] << shownBy(item);
            }
        };
        switch (need) {
        case Need::Hover:
            QTest::mouseMove(window, at);
            record(250);
            QTest::mouseMove(window, away);
            break;
        case Need::HoverAndMouse:
            QTest::mouseMove(window, at);
            QTest::mousePress(window, Qt::LeftButton, {}, at);
            record(150);
            QTest::mouseRelease(window, Qt::LeftButton, {}, at);
            record(100);
            QTest::mouseMove(window, away);
            break;
        case Need::Finger:
            QTest::touchEvent(window, touch).press(0, at, window);
            record(150);
            QTest::touchEvent(window, touch).release(0, at, window);
            break;
        case Need::ShortTap:
            QTest::touchEvent(window, touch).press(0, at, window);
            QTest::touchEvent(window, touch).release(0, at, window);
            break;
        case Need::Focus:
            item->forceActiveFocus(Qt::TabFocusReason);
            record(250);
            item->setFocus(false);
            break;
        case Need::Space:
            item->forceActiveFocus(Qt::TabFocusReason);
            QTest::keyPress(window, Qt::Key_Space);
            record(150);
            QTest::keyRelease(window, Qt::Key_Space);
            break;
        }
        record(420);
        SKIP_IF_ACTIVATION_LOST(stage);
        const bool taps = need != Need::Hover && need != Need::Focus;
        QCOMPARE(item->property("taps").toInt(), taps ? 1 : 0);

        // there was something to see
        const QVariantList early = frames[before].at(3);
        if (taps) {
            const auto ripple = [&early] {
                const auto own = early.at(7);
                return own.canConvert<QVector4D>() ? own.value<QVector4D>()
                                                   : early.at(4).value<QVector4D>();
            }();
            QVERIFY(ripple.w() > 0);
        } else {
            QVERIFY(early.at(3).toReal() > 0);
        }
        if (need == Need::Hover && button.startsWith("Filled")) {
            // the elevation fades in, also the first time
            const qreal elevation = early.at(2).toReal();
            QVERIFY2(elevation > 0 && elevation < 1, qPrintable(QString::number(elevation)));
            QCOMPARE(frames[before].at(25).at(2).toReal(), 1.0);
        }
    }
    QCOMPARE(frames[0].size(), frames[1].size());
    for (qsizetype frame = 0; frame < frames[0].size(); ++frame) {
        for (qsizetype value = 0; value < frames[0].at(frame).size(); ++value) {
            QVERIFY2(frames[0].at(frame).at(value) == frames[1].at(frame).at(value),
                     qPrintable(QStringLiteral("frame %1, value %2").arg(frame).arg(value)));
        }
    }
}

// An outline that comes after the state layers is still below them
void tst_FirstNeed::outlineBelowTheInk()
{
    SteppedScene stage(scene("IconButton { icon.name: \"add\"; checkable: true; checked: true;"
                             " variant: IconButton.Outlined }"));
    QVERIFY(stage.isValid());
    auto *item = stage.find(QStringLiteral("button"));
    QVERIFY(!partOf(item, "outline"));
    item->forceActiveFocus(Qt::TabFocusReason);
    QVERIFY(partOf(item, "ink"));
    item->setProperty("checked", false);
    stage.step(0);
    stage.step(100);
    QVERIFY(partOf(item, "outline"));
    QVERIFY(partOf(item, "ink")->z() > partOf(item, "outline")->z());
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_FirstNeed>(argc, argv);
}

#include "tst_firstneed.moc"
