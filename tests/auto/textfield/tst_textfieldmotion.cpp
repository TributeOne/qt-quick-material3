// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtQuick/QQuickWindow>
#include <QtQml/QQmlProperty>
#include <QtGui/QStyleHints>
#include <QtCore/QtMath>

#include <cmath>

// TextField at moments of its transitions, on the test's own clock (ink/steppedscene.h):
// the label that floats and its way back, the border's width, the hover blended over the
// fill, and the cursor's blinking with the flash time of the system and without it. The
// reference shows the settled states only (tools/golden/SCENES.md "text_field"); the
// moments here follow from the source's durations and curves, which are written down
// beside each test.
class tst_TextFieldMotion : public QObject
{
    Q_OBJECT

private slots:
    void cleanup();
    void labelFloats_data();
    void labelFloats();
    void labelReturns();
    void prefixTextFades();
    void borderWidens();
    void outlineWidensAndOpens();
    void hoverFadesIn();
    void cursorWithoutFlashTime_data();
    void cursorWithoutFlashTime();
    void cursorBlinks();
    void cursorStepsOnIOS();
    void cursorShownWholeWhenMoved();
};

// Curves.fastOutSlowIn, Cubic(0.4, 0.0, 0.2, 1.0) (input_decorator.dart:43; flutter
// 3.41.7: packages/flutter/lib/src/animation/curves.dart:1858), solved here on its own
// and not with the easing curve the style uses
static qreal fastOutSlowIn(qreal t)
{
    const auto bezier = [](qreal a, qreal b, qreal s) {
        return 3 * a * (1 - s) * (1 - s) * s + 3 * b * (1 - s) * s * s + s * s * s;
    };
    qreal low = 0.0;
    qreal high = 1.0;
    for (int i = 0; i < 60; ++i) {
        const qreal middle = (low + high) / 2;
        if (bezier(0.4, 0.2, middle) < t)
            low = middle;
        else
            high = middle;
    }
    return bezier(0.0, 1.0, (low + high) / 2);
}

static QByteArray fieldScene(const QByteArray &platform,
                             const QByteArray &extra = "filled: true")
{
    return "Rectangle { width: 320; height: 112; color: Theme.colorScheme.surface\n"
           "Theme.brightness: Theme.Light; Theme.platform: Theme."
            + platform
            + "\n"
              "Item { objectName: \"other\"; focus: true; width: 1; height: 1 }\n"
              "TextField { objectName: \"field\"; x: 20; y: (112 - height) / 2; width: 280\n"
              "labelText: \"Label\"\n"
            + extra + "\n} }";
}

static QQuickItem *partOf(QQuickItem *field, const char *name)
{
    return field->property(name).value<QQuickItem *>();
}

// The rectangle of an item in the scene
static QRectF sceneRect(const QQuickItem *item)
{
    return item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
}

// The cursor delegate the field made
static QQuickItem *cursorOf(QQuickItem *field)
{
    const auto children = field->childItems();
    for (QQuickItem *child : children) {
        if (child->property("caretItem").isValid())
            return child;
    }
    return nullptr;
}

void tst_TextFieldMotion::cleanup()
{
    QGuiApplication::styleHints()->setCursorFlashTime(1000);
}

void tst_TextFieldMotion::labelFloats_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<qreal>("restY");
    QTest::addColumn<qreal>("floatedY");

    // tools/golden/reference/text_field/filled.enabled.<platform>.light.json and
    // filled.focused.<platform>.light.json: the label at rest and floated, in the scene
    QTest::newRow("ios") << QByteArray("IOS") << 48.0 << 36.0;
    QTest::newRow("macos") << QByteArray("MacOS") << 48.0 << 36.0;
}

// The label floats in 167 ms along fastOutSlowIn (input_decorator.dart:42-43, :2068-2074)
// and is scaled from 1 to 0.75 about its corner (input_decorator.dart:44, :1664)
void tst_TextFieldMotion::labelFloats()
{
    QFETCH(QByteArray, platform);
    QFETCH(qreal, restY);
    QFETCH(qreal, floatedY);

    SteppedScene scene(fieldScene(platform));
    QVERIFY(scene.isValid());
    QQuickItem *field = scene.find(QStringLiteral("field"));
    QVERIFY(field);
    QQuickItem *label = partOf(field, "labelItem");
    QVERIFY(label);
    QCOMPARE(sceneRect(label).height(), 16.0);
    QCOMPARE(sceneRect(label).y(), restY);
    const qreal restWidth = sceneRect(label).width();

    field->forceActiveFocus(Qt::TabFocusReason);
    int elapsed = 0;
    for (const int at : { 0, 17, 42, 84, 125, 150, 167 }) {
        scene.step(at - elapsed);
        elapsed = at;
        const qreal progress = fastOutSlowIn(at / 167.0);
        const QRectF rect = sceneRect(label);
        const QByteArray what = QByteArray::number(at) + " ms";
        QVERIFY2(qAbs(rect.height() - 16.0 * (1.0 - 0.25 * progress)) < 0.01, what);
        QVERIFY2(qAbs(rect.width() - restWidth * (1.0 - 0.25 * progress)) < 0.01, what);
        QVERIFY2(qAbs(rect.y() - (restY + (floatedY - restY) * progress)) < 0.01, what);
        QCOMPARE(rect.x(), 36.0);
    }
    scene.step(100);
    QCOMPARE(sceneRect(label).height(), 12.0);
    QCOMPARE(sceneRect(label).y(), floatedY);
}

// Back along the flipped curve (input_decorator.dart:2070-2074): from 1 the value is
// 1 - fastOutSlowIn(t)
void tst_TextFieldMotion::labelReturns()
{
    SteppedScene scene(fieldScene("IOS"));
    QVERIFY(scene.isValid());
    QQuickItem *field = scene.find(QStringLiteral("field"));
    QQuickItem *label = partOf(field, "labelItem");
    field->forceActiveFocus(Qt::TabFocusReason);
    scene.step(400);
    QCOMPARE(sceneRect(label).height(), 12.0);

    scene.find(QStringLiteral("other"))->forceActiveFocus();
    QVERIFY(!field->hasActiveFocus());
    int elapsed = 0;
    for (const int at : { 0, 30, 84, 140, 167 }) {
        scene.step(at - elapsed);
        elapsed = at;
        const qreal progress = 1.0 - fastOutSlowIn(at / 167.0);
        QVERIFY2(qAbs(sceneRect(label).height() - 16.0 * (1.0 - 0.25 * progress)) < 0.01,
                 QByteArray::number(at) + " ms");
    }
    QCOMPARE(sceneRect(label).height(), 16.0);
    QCOMPARE(sceneRect(label).y(), 48.0);
}

// The text before the input comes and goes in 167 ms along fastOutSlowIn, both ways forward
// along the curve (an AnimatedOpacity, input_decorator.dart:1880-1883); the input stays where it
// is
void tst_TextFieldMotion::prefixTextFades()
{
    SteppedScene scene(fieldScene("IOS", "filled: true; prefixText: \"@\""));
    QVERIFY(scene.isValid());
    QQuickItem *field = scene.find(QStringLiteral("field"));
    QQuickItem *prefix = partOf(field, "prefixItem");
    QVERIFY(prefix);
    QCOMPARE(prefix->opacity(), 0.0);
    const qreal inputX = sceneRect(partOf(field, "inputItem")).x();
    for (const bool comes : { true, false }) {
        if (comes)
            field->forceActiveFocus(Qt::TabFocusReason);
        else
            scene.find(QStringLiteral("other"))->forceActiveFocus();
        int elapsed = 0;
        for (const int at : { 0, 40, 84, 140 }) {
            scene.step(at - elapsed);
            elapsed = at;
            const qreal progress = fastOutSlowIn(at / 167.0);
            QVERIFY2(qAbs(prefix->opacity() - (comes ? progress : 1.0 - progress)) < 0.01,
                     QByteArray::number(at) + " ms");
            QCOMPARE(sceneRect(partOf(field, "inputItem")).x(), inputX);
        }
        scene.step(100);
        QCOMPARE(prefix->opacity(), comes ? 1.0 : 0.0);
    }
}

// The border goes from the old side to the new one in 167 ms along fastOutSlowIn
// (input_decorator.dart:224-229, :249-254): the underline from 1 to 2 high
void tst_TextFieldMotion::borderWidens()
{
    SteppedScene scene(fieldScene("IOS"));
    QVERIFY(scene.isValid());
    QQuickItem *field = scene.find(QStringLiteral("field"));
    QQuickItem *indicator = partOf(field, "indicatorItem");
    QVERIFY(indicator);
    QCOMPARE(indicator->height(), 1.0);
    field->forceActiveFocus(Qt::TabFocusReason);
    int elapsed = 0;
    for (const int at : { 0, 40, 84, 120, 167 }) {
        scene.step(at - elapsed);
        elapsed = at;
        QVERIFY2(qAbs(indicator->height() - (1.0 + fastOutSlowIn(at / 167.0))) < 0.01,
                 QByteArray::number(at) + " ms");
        // the underline stays at the lower edge of the container
        const QRectF container = sceneRect(field->property("background").value<QQuickItem *>());
        QCOMPARE(sceneRect(indicator).bottom(), container.bottom());
    }
}

// The outline goes from 1 to 2 wide the same way, and its gap opens with the label's
// float from its start (input_border.dart:561-565, input_decorator.dart:2417)
void tst_TextFieldMotion::outlineWidensAndOpens()
{
    SteppedScene scene(fieldScene("IOS", "border: TextField.Outline"));
    QVERIFY(scene.isValid());
    QQuickItem *field = scene.find(QStringLiteral("field"));
    auto *container = field->property("background").value<QQuickItem *>();
    QQuickItem *outline = nullptr;
    const auto children = container->childItems();
    for (QQuickItem *child : children) {
        if (child->property("gapExtent").isValid())
            outline = child;
    }
    QVERIFY(outline);
    QCOMPARE(outline->property("strokeWidth").toReal(), 1.0);
    QCOMPARE(outline->property("gapExtent").toReal(), 0.0);
    const qreal restWidth = partOf(field, "labelItem")->width();
    field->forceActiveFocus(Qt::TabFocusReason);
    int elapsed = 0;
    for (const int at : { 0, 40, 84, 120, 167 }) {
        scene.step(at - elapsed);
        elapsed = at;
        const qreal progress = fastOutSlowIn(at / 167.0);
        const QByteArray what = QByteArray::number(at) + " ms";
        QVERIFY2(qAbs(outline->property("strokeWidth").toReal() - (1.0 + progress)) < 0.01, what);
        QVERIFY2(qAbs(outline->property("gapExtent").toReal()
                      - (restWidth * 0.75 + 8.0) * progress) < 0.01,
                 what);
        // the gap opens from its start, 4 before the label
        QVERIFY2(qAbs(outline->property("gapStart").toReal() - 12.0) < 0.001, what);
    }
}

// The hover color, black at 4 % in a light theme (theme_data.dart:564), comes over the fill
// in 15 ms without a curve (input_decorator.dart:207, :231, :234)
void tst_TextFieldMotion::hoverFadesIn()
{
    SteppedScene scene(fieldScene("IOS"));
    QVERIFY(scene.isValid());
    QQuickItem *field = scene.find(QStringLiteral("field"));
    auto *container = field->property("background").value<QQuickItem *>();
    QVERIFY(container);
    const QColor fill = container->property("color").value<QColor>();
    QQuickWindow *window = field->window();
    QTest::mouseMove(window, QPoint(300, 2));
    scene.step(20);
    QCOMPARE(container->property("color").value<QColor>(), fill);

    QTest::mouseMove(window, QPoint(160, 40));
    int elapsed = 0;
    for (const int at : { 0, 5, 10, 15 }) {
        scene.step(at - elapsed);
        elapsed = at;
        // 4 % kept in 8 bits, as Color.withOpacity keeps it (flutter: dart:ui
        // painting.dart:347): 10/255
        const qreal alpha = 10.0 / 255.0 * at / 15.0;
        const QColor shown = container->property("color").value<QColor>();
        const QByteArray what = QByteArray::number(at) + " ms: " + shown.name().toLatin1();
        QVERIFY2(qAbs(shown.redF() - (1 - alpha) * fill.redF()) < 0.0005, what);
        QVERIFY2(qAbs(shown.greenF() - (1 - alpha) * fill.greenF()) < 0.0005, what);
        QVERIFY2(qAbs(shown.blueF() - (1 - alpha) * fill.blueF()) < 0.0005, what);
    }
    // and out again
    QTest::mouseMove(window, QPoint(300, 2));
    scene.step(15);
    QCOMPARE(container->property("color").value<QColor>(), fill);
}

void tst_TextFieldMotion::cursorWithoutFlashTime_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::newRow("ios") << QByteArray("IOS");
    QTest::newRow("macos") << QByteArray("MacOS");
    QTest::newRow("android") << QByteArray("Android");
}

// A flash time of 0: the cursor does not blink and is fully opaque, as the capture
// program of the image comparison has it
void tst_TextFieldMotion::cursorWithoutFlashTime()
{
    QFETCH(QByteArray, platform);

    QGuiApplication::styleHints()->setCursorFlashTime(0);
    SteppedScene scene(fieldScene(platform));
    QVERIFY(scene.isValid());
    QQuickItem *field = scene.find(QStringLiteral("field"));
    field->forceActiveFocus(Qt::TabFocusReason);
    scene.step(0);
    QQuickItem *cursor = cursorOf(field);
    QVERIFY(cursor);
    auto *caret = cursor->property("caretItem").value<QQuickItem *>();
    QVERIFY(caret);
    for (int at = 0; at <= 3000; at += 125) {
        QVERIFY2(cursor->isVisible(), QByteArray::number(at) + " ms");
        QCOMPARE(caret->opacity(), 1.0);
        scene.step(125);
    }
}

// Half of the flash time on, half off (flutter 3.41.7:
// packages/flutter/lib/src/widgets/editable_text.dart:109)
void tst_TextFieldMotion::cursorBlinks()
{
    QGuiApplication::styleHints()->setCursorFlashTime(1000);
    SteppedScene scene(fieldScene("MacOS"));
    QVERIFY(scene.isValid());
    QQuickItem *field = scene.find(QStringLiteral("field"));
    field->forceActiveFocus(Qt::TabFocusReason);
    scene.step(0);
    auto *caret = cursorOf(field)->property("caretItem").value<QQuickItem *>();
    QVERIFY(caret);
    QCOMPARE(caret->opacity(), 1.0);
    scene.step(490);
    QCOMPARE(caret->opacity(), 1.0);
    scene.step(20);
    QCOMPARE(caret->opacity(), 0.0);
    scene.step(480);
    QCOMPARE(caret->opacity(), 0.0);
    scene.step(20);
    QCOMPARE(caret->opacity(), 1.0);
}

// On iOS the opacity goes down and up in steps of 0.25 (flutter 3.41.7:
// packages/flutter/lib/src/widgets/editable_text.dart:514-526)
void tst_TextFieldMotion::cursorStepsOnIOS()
{
    QGuiApplication::styleHints()->setCursorFlashTime(1000);
    SteppedScene scene(fieldScene("IOS"));
    QVERIFY(scene.isValid());
    QQuickItem *field = scene.find(QStringLiteral("field"));
    field->forceActiveFocus(Qt::TabFocusReason);
    scene.step(0);
    auto *caret = cursorOf(field)->property("caretItem").value<QQuickItem *>();
    QVERIFY(caret);
    const struct
    {
        int at;
        qreal opacity;
    } frames[] = { { 0, 1.0 },    { 530, 1.0 },  { 545, 0.75 }, { 580, 0.5 },
                   { 620, 0.25 }, { 660, 0.0 },  { 880, 0.0 },  { 895, 0.25 },
                   { 930, 0.5 },  { 970, 0.75 }, { 1005, 1.0 } };
    int elapsed = 0;
    for (const auto &frame : frames) {
        scene.step(frame.at - elapsed);
        elapsed = frame.at;
        QVERIFY2(qFuzzyCompare(caret->opacity() + 1.0, frame.opacity + 1.0),
                 QByteArray::number(frame.at) + " ms: " + QByteArray::number(caret->opacity()));
    }
}

// A cursor that moves is shown whole, and the blinking begins again
void tst_TextFieldMotion::cursorShownWholeWhenMoved()
{
    QGuiApplication::styleHints()->setCursorFlashTime(1000);
    SteppedScene scene(fieldScene("MacOS", "filled: true; text: \"Input text\""));
    QVERIFY(scene.isValid());
    QQuickItem *field = scene.find(QStringLiteral("field"));
    field->forceActiveFocus();
    scene.step(0);
    auto *caret = cursorOf(field)->property("caretItem").value<QQuickItem *>();
    QVERIFY(caret);
    scene.step(600);
    QCOMPARE(caret->opacity(), 0.0);
    QVERIFY(QQmlProperty::write(field, QStringLiteral("cursorPosition"), 2));
    scene.step(0);
    QCOMPARE(caret->opacity(), 1.0);
    scene.step(490);
    QCOMPARE(caret->opacity(), 1.0);
    scene.step(20);
    QCOMPARE(caret->opacity(), 0.0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_TextFieldMotion>(argc, argv);
}

#include "tst_textfieldmotion.moc"
