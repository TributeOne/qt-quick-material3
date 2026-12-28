// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

// What an ElevatedButton shows on its way from one state to the next, step by step: the fill
// of a button that is disabled, and the shadow of one whose shape changes.
class tst_ElevatedButton : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void disabledFillWaitsForTheShadow_data();
    void disabledFillWaitsForTheShadow();
    void enabledAgainDuringTheWait();
    void offOnOff();
    void anotherFillDuringTheWait_data();
    void anotherFillDuringTheWait();
    void anotherFillOfTheSameMoment();
    void anotherButtonDoesNotWait();
    void theShadowHasTheShapeOnItsWay();
};

static QByteArray scene(const QByteArray &button, bool expressive)
{
    return QByteArray("Item { width: 240; height: 120\nproperty bool dark: false\n")
            + "property bool expressive: " + (expressive ? "true" : "false") + "\n"
            + "Theme.brightness: dark ? Theme.Dark : Theme.Light\n"
            + "Theme.styleVariant: expressive ? Theme.Material3Expressive : Theme.Material3\n"
            + "Theme.platform: Theme.IOS\n" + button
            + " objectName: \"button\"; x: 30; y: 30; text: \"Label\" } }";
}

static QQuickItem *containerOf(const QQuickItem *button)
{
    return button->property("background").value<QQuickItem *>();
}

static QColor fillOf(const QQuickItem *button)
{
    return containerOf(button)->property("color").value<QColor>();
}

static qreal shownElevationOf(const QQuickItem *button)
{
    return containerOf(button)->property("animatedElevation").toReal();
}

void tst_ElevatedButton::initTestCase()
{
    // the first window of the program loses its activation (steppedscene.h)
    SteppedScene first("Item { width: 100; height: 100 }");
    QVERIFY(first.isValid());
    QTest::qWait(50);
}

void tst_ElevatedButton::disabledFillWaitsForTheShadow_data()
{
    QTest::addColumn<bool>("expressive");
    QTest::newRow("Material 3") << false;
    QTest::newRow("Expressive") << true;
}

// button_style_button.dart:535-561: the opaque fill stays until the elevation is 0, 200 ms
// later, and the translucent one is then there at once
void tst_ElevatedButton::disabledFillWaitsForTheShadow()
{
    QFETCH(bool, expressive);
    SteppedScene stage(scene("ElevatedButton {", expressive));
    QVERIFY(stage.isValid());
    QQuickItem *button = stage.find(QStringLiteral("button"));
    QVERIFY(button);
    stage.step(300);
    const QColor enabled = button->property("backgroundColor").value<QColor>();
    const QColor disabled = button->property("disabledBackgroundColor").value<QColor>();
    QCOMPARE(enabled.alpha(), 255);
    QVERIFY(disabled.alpha() < 255);
    QCOMPARE(fillOf(button), enabled);
    QCOMPARE(shownElevationOf(button), 1.0);

    button->setEnabled(false);
    stage.step(0);
    QCOMPARE(fillOf(button), enabled);
    for (int at = 50; at < 200; at += 50) {
        stage.step(50);
        QCOMPARE(fillOf(button), enabled);
        QVERIFY(shownElevationOf(button) > 0);
    }
    stage.step(50);
    QCOMPARE(shownElevationOf(button), 0.0);
    QCOMPARE(fillOf(button), disabled);

    button->setEnabled(true);
    stage.step(0);
    QCOMPARE(fillOf(button), enabled);

    // a second time as the first
    stage.step(300);
    button->setEnabled(false);
    stage.step(100);
    QCOMPARE(fillOf(button), enabled);
    stage.step(100);
    QCOMPARE(fillOf(button), disabled);
}

void tst_ElevatedButton::enabledAgainDuringTheWait()
{
    SteppedScene stage(scene("ElevatedButton {", false));
    QVERIFY(stage.isValid());
    QQuickItem *button = stage.find(QStringLiteral("button"));
    QVERIFY(button);
    stage.step(300);
    const QColor enabled = button->property("backgroundColor").value<QColor>();
    button->setEnabled(false);
    stage.step(100);
    button->setEnabled(true);
    for (int i = 0; i < 6; ++i) {
        stage.step(50);
        QCOMPARE(fillOf(button), enabled);
    }
    QCOMPARE(shownElevationOf(button), 1.0);
}

// Disabled a second time while the shadow comes back: the wait is that of the second time
void tst_ElevatedButton::offOnOff()
{
    SteppedScene stage(scene("ElevatedButton {", false));
    QVERIFY(stage.isValid());
    QQuickItem *button = stage.find(QStringLiteral("button"));
    QVERIFY(button);
    stage.step(300);
    const QColor enabled = button->property("backgroundColor").value<QColor>();
    const QColor disabled = button->property("disabledBackgroundColor").value<QColor>();
    button->setEnabled(false);
    stage.step(100);
    button->setEnabled(true);
    stage.step(60);
    QCOMPARE(fillOf(button), enabled);
    button->setEnabled(false);
    stage.step(0);
    for (int at = 50; at < 200; at += 50) {
        stage.step(50);
        QCOMPARE(fillOf(button), enabled);
    }
    stage.step(50);
    QCOMPARE(fillOf(button), disabled);
    QCOMPARE(shownElevationOf(button), 0.0);
}

void tst_ElevatedButton::anotherFillDuringTheWait_data()
{
    QTest::addColumn<bool>("ofTheScene");
    QTest::addColumn<QByteArray>("property");
    QTest::addColumn<QVariant>("value");
    QTest::newRow("the dark theme") << true << QByteArray("dark") << QVariant(true);
    QTest::newRow("Expressive") << true << QByteArray("expressive") << QVariant(true);
    QTest::newRow("a translucent fill of the app")
            << false << QByteArray("disabledBackgroundColor") << QVariant(QColor(0, 0, 255, 64));
    QTest::newRow("an opaque fill of the app")
            << false << QByteArray("disabledBackgroundColor") << QVariant(QColor(0, 0, 255));
}

// The source puts the fill off only when the elevation changes with it. What builds the
// button anew later finds the elevation it was given, and the fill of that moment is there at
// once, while the shadow is still on its way (button_style_button.dart:539-561)
void tst_ElevatedButton::anotherFillDuringTheWait()
{
    QFETCH(bool, ofTheScene);
    QFETCH(QByteArray, property);
    QFETCH(QVariant, value);
    SteppedScene stage(scene("ElevatedButton {", false));
    QVERIFY(stage.isValid());
    QQuickItem *button = stage.find(QStringLiteral("button"));
    QVERIFY(button);
    stage.step(300);
    const QColor enabled = button->property("backgroundColor").value<QColor>();
    const QColor before = button->property("disabledBackgroundColor").value<QColor>();
    button->setEnabled(false);
    stage.step(100);
    QCOMPARE(fillOf(button), enabled);

    QQuickItem *changed = ofTheScene ? stage.root() : button;
    QVERIFY(changed->setProperty(property.constData(), value));
    stage.step(0);
    const QColor after = button->property("disabledBackgroundColor").value<QColor>();
    QVERIFY(after != before);
    QVERIFY(shownElevationOf(button) > 0);
    QCOMPARE(fillOf(button), after);
    // and stays
    for (int i = 0; i < 6; ++i) {
        stage.step(50);
        QCOMPARE(fillOf(button), after);
    }
    QCOMPARE(shownElevationOf(button), 0.0);
}

// Disabled and given another theme in one moment: the source builds the button once then, with
// the new elevation, and the fill waits
void tst_ElevatedButton::anotherFillOfTheSameMoment()
{
    SteppedScene stage(scene("ElevatedButton {", false));
    QVERIFY(stage.isValid());
    QQuickItem *button = stage.find(QStringLiteral("button"));
    QVERIFY(button);
    stage.step(300);
    button->setEnabled(false);
    QVERIFY(stage.root()->setProperty("dark", true));
    stage.step(0);
    const QColor disabled = button->property("disabledBackgroundColor").value<QColor>();
    for (int at = 50; at < 200; at += 50) {
        stage.step(50);
        QCOMPARE(fillOf(button).alpha(), 255);
    }
    stage.step(50);
    QCOMPARE(fillOf(button), disabled);
    QCOMPARE(shownElevationOf(button), 0.0);
}

// The buttons without an elevation at rest change their fill at once, as before
void tst_ElevatedButton::anotherButtonDoesNotWait()
{
    SteppedScene stage(scene("FilledButton {", false));
    QVERIFY(stage.isValid());
    QQuickItem *button = stage.find(QStringLiteral("button"));
    QVERIFY(button);
    stage.step(300);
    button->setEnabled(false);
    stage.step(0);
    QCOMPARE(fillOf(button), button->property("disabledBackgroundColor").value<QColor>());
}

// The shadow is that of the shape the container shows (material.dart:870-927)
void tst_ElevatedButton::theShadowHasTheShapeOnItsWay()
{
    SteppedScene stage(scene("ElevatedButton { checkable: true;", true));
    QVERIFY(stage.isValid());
    QQuickItem *button = stage.find(QStringLiteral("button"));
    QVERIFY(button);
    stage.step(300);
    QQuickItem *container = containerOf(button);
    const auto *shadow = container->property("shadow").value<QQuickItem *>();
    QVERIFY(shadow);
    const char *const corners[] = { "topLeftRadius", "topRightRadius", "bottomLeftRadius",
                                    "bottomRightRadius" };
    const qreal atRest = container->property("radius").toReal();
    QVERIFY(button->setProperty("checked", true));
    // the way begins with the next frame
    stage.step(0);
    qreal before = atRest;
    for (int at = 50; at <= 200; at += 50) {
        stage.step(50);
        const qreal radius = container->property("radius").toReal();
        QVERIFY(radius < before);
        before = radius;
        for (const char *corner : corners)
            QCOMPARE(shadow->property(corner).toReal(), radius);
        QCOMPARE(shadow->size(), container->size());
        QCOMPARE(shadow->property("elevation").toReal(), 1.0);
    }
    // the selected shape of the small size
    // (generated/elevated_button_defaults_m3e.g.dart:268-295)
    QCOMPARE(before, 12.0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_ElevatedButton>(argc, argv);
}

#include "tst_elevatedbutton.moc"
