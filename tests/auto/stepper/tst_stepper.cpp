// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "stepper/stepbody.h"
#include "stepper/steplook.h"
#include "stepper/stepmotion.h"
#include "stepper/stepperframe.h"

#include <QtCore/QAbstractAnimation>
#include <QtCore/QEasingCurve>
#include <QtCore/QRegularExpression>
#include <QtGui/QPointingDevice>
#include <QtQml/QQmlContext>
#include <QtQml/QQmlExpression>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>

#include <cmath>

using Material3::Step;
using Material3::StepBody;
using Material3::StepHeight;
using Material3::StepLook;

// Stepper with Step (stepper.dart): its layout in both types, its colors, the taps and the keys,
// and its motion on the test's own clock (ink/steppedscene.h). For assistive technology:
// tst_steppertold.cpp.
class tst_Stepper : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void vertical();
    void verticalHeights();
    void verticalMargins();
    void mirrored();
    void horizontal();
    void horizontalLabels();
    void horizontalIconHeight();
    void horizontalShort();
    void horizontalMargins();
    void elevation();
    void lineBesideTheContent();
    void ownPaddings();
    void colors_data();
    void colors();
    void ownColors();
    void marks();
    void ownIcon();
    void iconChangesAtOnce();
    void iconFades();
    void circleFades();
    void textsFade();
    void otherThemeAtOnce();
    void opensAndCloses();
    void turnsOnTheWay();
    void otherPanel();
    void heightFollows();
    void notSeen();
    void contentStays();
    void otherType();
    void stepsCome();
    void stepsReplaced_data();
    void stepsReplaced();
    void stepsGo_data();
    void stepsGo();
    void oneStep();
    void noStep();
    void closesOutOfSight();
    void taps_data();
    void taps();
    void keys();
    void controls();
    void ownControls();
    void closingTakesNoPress();
    void focusGoesToTheHeader_data();
    void focusGoesToTheHeader();
    void scrollsToTheStep();
    void contentIsDragged_data();
    void contentIsDragged();
    void inkStaysOnTheHeader();
    void ink();

private:
    QPointingDevice *m_touch = nullptr;
};

static int runningClocks()
{
    int count = 0;
    const auto animations = qApp->findChildren<QAbstractAnimation *>();
    for (const QAbstractAnimation *animation : animations)
        count += animation->state() == QAbstractAnimation::Running;
    return count;
}

static void draw(SteppedScene &scene)
{
    scene.grab();
    scene.step(0);
}

static bool near(double a, double b, double tolerance = 0.01)
{
    if (std::abs(a - b) <= tolerance)
        return true;
    qWarning() << a << "and not" << b;
    return false;
}

static bool sameColor(const QColor &a, const QColor &b, int tolerance = 1)
{
    const auto close = [tolerance](int x, int y) { return std::abs(x - y) <= tolerance; };
    if (close(a.red(), b.red()) && close(a.green(), b.green()) && close(a.blue(), b.blue())
        && close(a.alpha(), b.alpha()))
        return true;
    qWarning().noquote() << a.name(QColor::HexArgb) << "and not" << b.name(QColor::HexArgb);
    return false;
}

static QColor mix(const QColor &a, const QColor &b, double t)
{
    const auto channel = [t](double from, double to) { return float(from + (to - from) * t); };
    return QColor::fromRgbF(channel(a.redF(), b.redF()), channel(a.greenF(), b.greenF()),
                            channel(a.blueF(), b.blueF()), channel(a.alphaF(), b.alphaF()));
}

static double fastOutSlowIn(double t)
{
    QEasingCurve curve(QEasingCurve::BezierSpline);
    curve.addCubicBezierSegment({ 0.4, 0.0 }, { 0.2, 1.0 }, { 1.0, 1.0 });
    return curve.valueForProgress(qBound(0.0, t, 1.0));
}

// Three steps with contents of 100, 60 and 100
static QByteArray page(const QByteArray &more, const QByteArray &around = {})
{
    return "Rectangle { id: page; width: 400; height: 700; color: \"white\"\n"
           "property bool dark: false; property bool rtl: false\n"
           "property list<int> taps: []; property int continues: 0; property int cancels: 0\n"
           "Theme.brightness: dark ? Theme.Dark : Theme.Light; Theme.platform: Theme.IOS\n"
            + around
            + "Stepper { id: stepper; objectName: \"stepper\"; width: page.width\n"
              "LayoutMirroring.enabled: page.rtl; LayoutMirroring.childrenInherit: true\n"
              "onStepTapped: step => page.taps.push(step)\n"
              "onStepContinue: ++page.continues; onStepCancel: ++page.cancels\n"
              "Step { objectName: \"s0\"; title: \"One\"; subtitle: \"Sub\"\n"
              "  content: Rectangle { objectName: \"c0\"; implicitHeight: 100; color: \"red\"\n"
              "    TextInput { objectName: \"field\"; width: 50; height: 20 } } }\n"
              "Step { objectName: \"s1\"; title: \"Two\"\n"
              "  content: Item { objectName: \"c1\"; implicitHeight: 60 } }\n"
              "Step { objectName: \"s2\"; title: \"Three\"\n"
              "  content: Item { objectName: \"c2\"; implicitHeight: 100 } }\n"
            + more + " } }";
}

static QQuickItem *stepper(SteppedScene &scene)
{
    return scene.find("stepper");
}

static QQuickItem *called(QQuickItem *item, const char *method, int index)
{
    QQuickItem *result = nullptr;
    QMetaObject::invokeMethod(item, method, Q_RETURN_ARG(QQuickItem *, result), Q_ARG(int, index));
    return result;
}

static QQuickItem *header(SteppedScene &scene, int index)
{
    return called(stepper(scene), "headerAt", index);
}

static StepBody *body(SteppedScene &scene, int index)
{
    return qobject_cast<StepBody *>(called(stepper(scene), "bodyAt", index));
}

static QQuickItem *part(const QObject *item, const char *name)
{
    return item->property(name).value<QQuickItem *>();
}

static StepLook *look(SteppedScene &scene, int index)
{
    return header(scene, index)->property("look").value<StepLook *>();
}

static Step *step(SteppedScene &scene, int index)
{
    return header(scene, index)->property("step").value<Step *>();
}

static QRectF rect(const QQuickItem *item, const QQuickItem *in)
{
    return item->mapRectToItem(in, item->boundingRect());
}

static bool sameRect(const QRectF &a, const QRectF &b)
{
    const bool same = std::abs(a.x() - b.x()) < 0.01 && std::abs(a.y() - b.y()) < 0.01
            && std::abs(a.width() - b.width()) < 0.01 && std::abs(a.height() - b.height()) < 0.01;
    if (!same)
        qWarning() << a << "and not" << b;
    return same;
}

static QColor scheme(SteppedScene &scene, const char *name)
{
    QQmlExpression expression(qmlContext(scene.root()), scene.root(),
                              QByteArray("Theme.colorScheme.") + name);
    return expression.evaluate().value<QColor>();
}

// The line that is drawn beside an item, one of its siblings or children
static QQuickItem *lineIn(const QQuickItem *item)
{
    const auto children = item->childItems();
    for (QQuickItem *child : children) {
        if (child->inherits("QQuickRectangle"))
            return child;
    }
    return nullptr;
}

// The ink on the surface of a horizontal header that belongs to a step
static QQuickItem *inkOf(SteppedScene &scene, int index)
{
    const auto children = part(stepper(scene), "background")->childItems();
    for (QQuickItem *child : children) {
        if (child->property("tabRect").isValid() && part(child, "tab") == header(scene, index))
            return child;
    }
    return nullptr;
}

static void tap(SteppedScene &scene, QPointingDevice *device, const QQuickItem *item)
{
    const QPoint point = item->mapToScene(item->boundingRect().center()).toPoint();
    QTest::touchEvent(item->window(), device).press(0, point);
    QTest::touchEvent(item->window(), device).release(0, point);
    scene.step(0);
}

// The view around the content of a horizontal stepper
static QQuickItem *contentView(const QQuickItem *item)
{
    const auto children = item->childItems();
    for (QQuickItem *child : children) {
        if (child->inherits("QQuickFlickable"))
            return child;
        if (QQuickItem *view = contentView(child))
            return view;
    }
    return nullptr;
}

void tst_Stepper::initTestCase()
{
    m_touch = QTest::createTouchDevice();
}

void tst_Stepper::init()
{
    // also of a binding that is evaluated while steps come and go
    QTest::failOnWarning(QRegularExpression("TypeError|ReferenceError|Binding loop|Unable to"));
}

// S:790-815, 128-134, 642-644
void tst_Stepper::vertical()
{
    SteppedScene scene(page("currentStep: 0"));
    QVERIFY(scene.isValid());
    QQuickItem *item = stepper(scene);
    // the headers, and the open step: its content, the controls and 24
    QCOMPARE(item->height(), 3 * 72 + 100 + 64 + 24);
    QCOMPARE(rect(header(scene, 0), item), QRectF(0, 0, 400, 72));
    QCOMPARE(rect(header(scene, 1), item), QRectF(0, 72 + 188, 400, 72));
    const QQuickItem *first = header(scene, 0);
    QCOMPARE(rect(part(first, "iconItem"), item), QRectF(24, 24, 24, 24));
    // bodyLarge, 24, and bodySmall, 16, with 2 between, in the middle
    QCOMPARE(rect(part(first, "titleItem"), item).topLeft(), QPointF(60, 15));
    QCOMPARE(part(first, "titleItem")->height(), 24.0);
    QCOMPARE(rect(part(first, "subtitleItem"), item).topLeft(), QPointF(60, 41));
    QCOMPARE(part(first, "subtitleItem")->height(), 16.0);
    QCOMPARE(part(header(scene, 1), "subtitleItem"), nullptr);
    QCOMPARE(part(first, "lineAboveItem"), nullptr);
    QCOMPARE(rect(part(first, "lineBelowItem"), item), QRectF(35.5, 56, 1, 16));
    QCOMPARE(rect(part(header(scene, 1), "lineAboveItem"), item), QRectF(35.5, 260, 1, 16));
    QCOMPARE(part(header(scene, 2), "lineBelowItem"), nullptr);
    QCOMPARE(rect(scene.find("c0"), item), QRectF(60, 72, 316, 100));
    const QQuickItem *controls = part(item, "controlsItem");
    QCOMPARE(rect(controls, item), QRectF(60, 172, 316, 64));
    const QQuickItem *next = part(controls, "continueItem");
    const QQuickItem *cancel = part(controls, "cancelItem");
    QCOMPARE(next->height(), 48.0);
    QCOMPARE(cancel->x(), next->width() + 8);
    QCOMPARE(next->property("leftPadding").toReal(), 16.0);
    QVERIFY(body(scene, 0)->isOpen());
    QCOMPARE(body(scene, 1)->height(), 0.0);
    QVERIFY(!scene.find("c1")->isVisible());
    // nothing is on the clock at rest
    draw(scene);
    QCOMPARE(runningClocks(), 0);
}

// The heights of the source's own test with contents of 100 (stepper_test.dart)
void tst_Stepper::verticalHeights()
{
    SteppedScene scene("Item { width: 400; height: 700; Stepper { objectName: \"stepper\"\n"
                       "width: 400; Theme.platform: Theme.IOS\n"
                       "Step { title: \"1\"; content: Item { implicitHeight: 100 } }\n"
                       "Step { title: \"2\"; content: Item { implicitHeight: 100 } } } }");
    QCOMPARE(stepper(scene)->height(), 332.0);
}

// S:818-826, 833-838, 536
void tst_Stepper::verticalMargins()
{
    SteppedScene scene(page("stepIconMargin: 10; stepIconWidth: 40; stepIconHeight: 40\n"
                            "connectorThickness: 4; headerVerticalPadding: 3\n"));
    const QQuickItem *item = stepper(scene);
    const QQuickItem *first = header(scene, 0);
    // 3 + 16 + 10 + 40 + 10 + 16 + 3
    QCOMPARE(first->height(), 98.0);
    QCOMPARE(rect(part(first, "iconItem"), item), QRectF(34, 29, 40, 40));
    QCOMPARE(rect(part(first, "lineBelowItem"), item), QRectF(52, 79, 4, 16));
    QCOMPARE(part(first, "titleItem")->mapToItem(item, QPointF()).x(), 24.0 + 60 + 12);
    QCOMPARE(scene.find("c0")->mapToItem(item, QPointF()).x(), 70.0);
}

void tst_Stepper::mirrored()
{
    SteppedScene scene(page("currentStep: 0"));
    scene.root()->setProperty("rtl", true);
    scene.step(0);
    const QQuickItem *item = stepper(scene);
    QCOMPARE(rect(part(header(scene, 0), "iconItem"), item), QRectF(352, 24, 24, 24));
    QCOMPARE(rect(part(header(scene, 0), "titleItem"), item).topRight(), QPointF(340, 15));
    QCOMPARE(rect(scene.find("c0"), item), QRectF(24, 72, 316, 100));
    const QQuickItem *controls = part(item, "controlsItem");
    const QQuickItem *next = part(controls, "continueItem");
    QCOMPARE(next->x() + next->width(), 316.0);

    stepper(scene)->setProperty("type", 1);
    draw(scene);
    const QRectF first = rect(header(scene, 0), item);
    const QRectF second = rect(header(scene, 1), item);
    QVERIFY(near(first.right(), 376));
    QVERIFY(second.right() < first.left());
    QCOMPARE(part(header(scene, 0), "iconItem")->mapToItem(item, QPointF()).x(), 352.0);
}

// S:904-999
void tst_Stepper::horizontal()
{
    SteppedScene scene(page("type: Stepper.Horizontal"));
    const QQuickItem *item = stepper(scene);
    // the header, 24, the content, the controls, 24
    QCOMPARE(item->height(), 72.0 + 24 + 100 + 64 + 24);
    QCOMPARE(rect(part(item, "background"), item), QRectF(0, 0, 400, 72));
    const QQuickItem *first = header(scene, 0);
    QCOMPARE(rect(part(first, "iconItem"), item), QRectF(24, 24, 24, 24));
    QCOMPARE(rect(part(first, "titleItem"), item).topLeft(), QPointF(60, 15));
    const double texts = std::max(part(first, "titleItem")->implicitWidth(),
                                  part(first, "subtitleItem")->implicitWidth());
    QVERIFY(near(first->width(), 24 + 12 + texts));
    // the last step ends at the padding, and the two lines are as long as each other
    const QRectF second = rect(header(scene, 1), item);
    const QRectF third = rect(header(scene, 2), item);
    QVERIFY(near(third.right(), 376));
    QVERIFY(near(second.left() - rect(first, item).right(), third.left() - second.right()));
    QCOMPARE(rect(scene.find("c0"), item), QRectF(24, 96, 352, 100));
    QCOMPARE(rect(part(item, "controlsItem"), item), QRectF(24, 196, 352, 64));
}

// S:921-929, 458-460
void tst_Stepper::horizontalLabels()
{
    SteppedScene scene(page("type: Stepper.Horizontal"));
    step(scene, 0)->setLabel("Label");
    draw(scene);
    const QQuickItem *item = stepper(scene);
    QCOMPARE(part(item, "background")->height(), 104.0);
    const QRectF icon = rect(part(header(scene, 0), "iconItem"), item);
    // (104 - 24 - 40 - 24) / 2 + 24 + 8
    QCOMPARE(icon.y(), 40.0);
    const QRectF label = rect(part(header(scene, 0), "labelItem"), item);
    QCOMPARE(label.y(), 72.0);
    QVERIFY(near(label.center().x(), icon.center().x()));
    // one without a label in the middle
    QCOMPARE(rect(part(header(scene, 1), "iconItem"), item).y(), 40.0);
    QCOMPARE(part(header(scene, 1), "labelItem"), nullptr);
}

void tst_Stepper::horizontalIconHeight()
{
    SteppedScene scene(page("type: Stepper.Horizontal; stepIconHeight: 40; stepIconWidth: 40"));
    const QQuickItem *background = part(stepper(scene), "background");
    QCOMPARE(background->height(), 80.0);
    step(scene, 0)->setLabel("Label");
    scene.step(0);
    QCOMPARE(background->height(), 100.0);
    // the column is 104 high in 100 and begins at the top
    QCOMPARE(part(header(scene, 0), "iconItem")->mapToItem(background, QPointF()).y(), 32.0);
}

// The content scrolls below a header that stands (S:982)
void tst_Stepper::horizontalShort()
{
    SteppedScene scene(page("type: Stepper.Horizontal; height: 150"));
    const QQuickItem *item = stepper(scene);
    QCOMPARE(part(item, "background")->height(), 72.0);
    const QQuickItem *view = body(scene, 0)->parentItem()->parentItem();
    QCOMPARE(view->height(), 78.0);
    QCOMPARE(view->property("contentHeight").toReal(), 212.0);
    QVERIFY(view->clip());
}

// S:933, 942-947, 536
void tst_Stepper::horizontalMargins()
{
    SteppedScene scene(page("type: Stepper.Horizontal; stepIconMargin: 10; connectorThickness: 4"));
    draw(scene);
    const QQuickItem *item = stepper(scene);
    const QQuickItem *first = header(scene, 0);
    const double texts = std::max(part(first, "titleItem")->implicitWidth(),
                                  part(first, "subtitleItem")->implicitWidth());
    QCOMPARE(rect(part(first, "iconItem"), item), QRectF(34, 24, 24, 24));
    // the icon with 10 on both sides, and the texts with 10 on both sides
    QCOMPARE(part(first, "titleItem")->mapToItem(item, QPointF()).x(), 24.0 + 44 + 10);
    QVERIFY(near(first->width(), 44 + 20 + texts));
    const QQuickItem *line = lineIn(first);
    QVERIFY(line && line->isVisible());
    const QRectF place = rect(line, item);
    QVERIFY(near(place.left(), rect(first, item).right() + 10));
    QVERIFY(near(place.right(), rect(header(scene, 1), item).left() - 10));
    QCOMPARE(place.height(), 4.0);
    QCOMPARE(place.center().y(), 36.0);
    // that of the step itself
    step(scene, 0)->setConnectorThickness(6);
    QCOMPARE(rect(line, item).height(), 6.0);
    QCOMPARE(rect(line, item).center().y(), 36.0);
    QCOMPARE(lineIn(header(scene, 1))->height(), 4.0);
    QVERIFY(!lineIn(header(scene, 2))->isVisible());

    // without a margin 8 at both ends (S:942)
    stepper(scene)->setProperty("stepIconMargin", -1);
    draw(scene);
    QVERIFY(near(rect(line, item).left(), rect(first, item).right() + 8));
    QVERIFY(near(rect(line, item).right(), rect(header(scene, 1), item).left() - 8));
}

// S:973; material.dart:205
void tst_Stepper::elevation()
{
    SteppedScene scene(page("type: Stepper.Horizontal"));
    draw(scene);
    const QQuickItem *shadow = nullptr;
    const auto children = part(stepper(scene), "background")->parentItem()->childItems();
    for (const QQuickItem *child : children) {
        if (child->property("elevation").isValid())
            shadow = child;
    }
    QVERIFY(shadow);
    QCOMPARE(shadow->property("elevation").toReal(), 2.0);
    stepper(scene)->setProperty("elevation", 6);
    draw(scene);
    scene.step(250);
    QCOMPARE(shadow->property("elevation").toReal(), 6.0);
}

// S:830-848
void tst_Stepper::lineBesideTheContent()
{
    SteppedScene scene(page(""));
    draw(scene);
    const QQuickItem *item = stepper(scene);
    const auto lineBeside = [&scene](int index) {
        return lineIn(body(scene, index)->parentItem());
    };
    QVERIFY(lineBeside(0)->isVisible());
    QCOMPARE(rect(lineBeside(0), item), QRectF(35.5, 72, 1, 188));
    QCOMPARE(lineBeside(0)->property("color").value<QColor>(), QColor("#bdbdbd"));
    step(scene, 0)->setActive(true);
    draw(scene);
    QCOMPARE(lineBeside(0)->property("color").value<QColor>(), scheme(scene, "primary"));
    // not beside the last one (S:843)
    stepper(scene)->setProperty("currentStep", 2);
    draw(scene);
    scene.step(250);
    draw(scene);
    QVERIFY(!lineBeside(2)->isVisible());
    // the header's padding does not move it, an icon and its margin do
    stepper(scene)->setProperty("currentStep", 0);
    stepper(scene)->setProperty("headerHorizontalPadding", 40);
    stepper(scene)->setProperty("stepIconMargin", 10);
    stepper(scene)->setProperty("stepIconWidth", 40);
    stepper(scene)->setProperty("stepIconHeight", 40);
    stepper(scene)->setProperty("connectorThickness", 4);
    draw(scene);
    QCOMPARE(lineBeside(0)->mapToItem(item, QPointF()).x(), 24.0 + 10 + 20 - 2);
    QCOMPARE(lineBeside(0)->width(), 4.0);
}

// S:823-826, 852, 906-907, 975, 986
void tst_Stepper::ownPaddings()
{
    SteppedScene scene(page("contentStartPadding: 30; contentEndPadding: 10; contentTopPadding: 5\n"
                            "contentBottomPadding: 7; headerHorizontalPadding: 40\n"));
    draw(scene);
    const QQuickItem *item = stepper(scene);
    QCOMPARE(rect(scene.find("c0"), item), QRectF(30, 77, 360, 100));
    QCOMPARE(item->height(), 3 * 72 + 5 + 100 + 64 + 7.0);
    QCOMPARE(part(header(scene, 0), "iconItem")->mapToItem(item, QPointF()).x(), 40.0);
    stepper(scene)->setProperty("type", 1);
    draw(scene);
    QCOMPARE(rect(scene.find("c0"), item), QRectF(30, 77, 360, 100));
    QCOMPARE(item->height(), 72 + 5 + 100 + 64 + 7.0);
    QCOMPARE(part(header(scene, 0), "iconItem")->mapToItem(item, QPointF()).x(), 40.0);
    QVERIFY(near(rect(header(scene, 2), item).right(), 360));
}

void tst_Stepper::colors_data()
{
    QTest::addColumn<bool>("dark");
    QTest::newRow("light") << false;
    QTest::newRow("dark") << true;
}

// S:486-532, 706-752, 118-123
void tst_Stepper::colors()
{
    QFETCH(bool, dark);
    SteppedScene scene(page(""));
    scene.root()->setProperty("dark", dark);
    step(scene, 0)->setActive(true);
    scene.step(0);
    draw(scene);
    scene.step(300);
    const StepLook *active = look(scene, 0);
    const StepLook *plain = look(scene, 1);
    QCOMPARE(active->circleColor(), scheme(scene, dark ? "secondary" : "primary"));
    QCOMPARE(active->markColor(), dark ? QColor(0, 0, 0, 0xdd) : QColor(Qt::white));
    QCOMPARE(plain->markColor(), QColor(Qt::white));
    if (dark) {
        QCOMPARE(plain->circleColor(), scheme(scene, "surface"));
    } else {
        QColor faint = scheme(scene, "onSurface");
        faint.setAlpha(97); // 0.38
        QVERIFY(sameColor(plain->circleColor(), faint));
    }
    QCOMPARE(active->lineColor(), scheme(scene, "primary"));
    QCOMPARE(plain->lineColor(), QColor("#bdbdbd"));
    QCOMPARE(plain->titleColor(), scheme(scene, "onSurface"));

    step(scene, 1)->setState(Step::Disabled);
    step(scene, 2)->setState(Step::Error);
    draw(scene);
    scene.step(300);
    QCOMPARE(plain->titleColor(), QColor(dark ? "#62ffffff" : "#61000000"));
    QCOMPARE(plain->labelColor(), plain->titleColor());
    const QColor error(dark ? "#ef5350" : "#f44336");
    QCOMPARE(look(scene, 2)->titleColor(), error);
    QCOMPARE(look(scene, 2)->triangleColor(), error);

    // the first line of a step is that of the step before
    QCOMPARE(part(header(scene, 1), "lineAboveItem")->property("color").value<QColor>(),
             scheme(scene, "primary"));
    QCOMPARE(part(header(scene, 1), "lineBelowItem")->property("color").value<QColor>(),
             QColor("#bdbdbd"));

    // what is drawn
    const QImage image = scene.grab();
    const auto over = [](const QColor &color, const QColor &below) {
        return mix(below, QColor(color.rgb()), color.alphaF());
    };
    const QQuickItem *first = part(header(scene, 0), "iconItem");
    const QPointF place = first->mapToScene(QPointF(4, 12));
    QVERIFY(sameColor(SteppedScene::colorAt(image, place.x(), place.y()),
                      over(active->circleColor(), Qt::white), 2));
    const QPointF tip = part(header(scene, 2), "iconItem")->mapToScene(QPointF(4, 21));
    QVERIFY(sameColor(SteppedScene::colorAt(image, tip.x(), tip.y()), error, 2));
}

// S:523-526, 544, 564, 945-951
void tst_Stepper::ownColors()
{
    SteppedScene scene(page("type: Stepper.Horizontal; connectorColor: \"#112233\"\n"
                            "disabledConnectorColor: \"#445566\""));
    step(scene, 0)->setActive(true);
    draw(scene);
    scene.step(300);
    QCOMPARE(look(scene, 0)->circleColor(), QColor("#112233"));
    QCOMPARE(look(scene, 0)->ownLineColor(), QColor("#112233"));
    QCOMPARE(look(scene, 1)->circleColor(), QColor("#445566"));
    step(scene, 1)->setColor("#abcdef");
    step(scene, 1)->setConnectorColor("#fedcba");
    step(scene, 1)->setErrorColor("#123456");
    draw(scene);
    scene.step(300);
    QCOMPARE(look(scene, 1)->circleColor(), QColor("#abcdef"));
    QCOMPARE(look(scene, 1)->ownLineColor(), QColor("#fedcba"));
    QCOMPARE(look(scene, 1)->triangleColor(), QColor("#123456"));
    stepper(scene)->setProperty("connectorColor", QColor());
    draw(scene);
    scene.step(300);
    QCOMPARE(look(scene, 0)->circleColor(), scheme(scene, "primary"));
}

// S:511-516, 579
void tst_Stepper::marks()
{
    SteppedScene scene(page(""));
    const auto mark = [&] { return part(part(header(scene, 1), "iconItem"), "markItem"); };
    QCOMPARE(mark()->property("text").toString(), QString("2"));
    QCOMPARE(mark()->height(), 17.0); // 12 * 1.43
    const auto change = [&](Step::State state) {
        step(scene, 1)->setState(state);
        draw(scene);
    };
    change(Step::Editing);
    QCOMPARE(mark()->property("name").toString(), QString("edit"));
    QCOMPARE(mark()->width(), 18.0);
    change(Step::Complete);
    QCOMPARE(mark()->property("name").toString(), QString("check"));
    change(Step::Disabled);
    QCOMPARE(mark()->property("text").toString(), QString("2"));
    change(Step::Error);
    QCOMPARE(mark()->property("text").toString(), QString("!"));
    const QQuickItem *triangle = part(part(header(scene, 1), "iconItem"), "triangleItem");
    QVERIFY(triangle);
    QVERIFY(near(triangle->height(), 24 * 0.866025));
    QVERIFY(near(mark()->mapToItem(triangle, QPointF()).y(), (triangle->height() - 17) / 2));
}

void tst_Stepper::ownIcon()
{
    SteppedScene scene(page("Step { title: \"Four\"; icon: Item { objectName: \"own\"; width: 10\n"
                            "height: 10 } }"));
    const QQuickItem *own = scene.find("own");
    const QQuickItem *icon = part(header(scene, 3), "iconItem");
    QCOMPARE(rect(own, icon), QRectF(7, 7, 10, 10));
    QCOMPARE(part(icon, "markItem"), own);
    step(scene, 3)->setState(Step::Error);
    draw(scene);
    const double height = 24 * 0.866025;
    QVERIFY(sameRect(rect(own, icon),
                     QRectF(7, (24 - height) / 2 + (height - 10) * 0.9, 10, 10)));
    step(scene, 3)->setIcon(nullptr);
    draw(scene);
    QCOMPARE(own->parentItem(), nullptr);
    step(scene, 3)->setState(Step::Indexed);
    draw(scene);
}

// A cross fade that is new stands at its end (S:592-604)
void tst_Stepper::iconChangesAtOnce()
{
    SteppedScene scene(page(""));
    draw(scene);
    step(scene, 0)->setState(Step::Error);
    step(scene, 0)->setActive(true);
    draw(scene);
    const StepLook *shown = look(scene, 0);
    QCOMPARE(shown->circleOpacity(), 0.0);
    QCOMPARE(shown->triangleOpacity(), 1.0);
    // the circle that is not seen has its color at once as well
    QCOMPARE(shown->circleColor(), scheme(scene, "primary"));
}

// The second change in a row is the one that is seen (S:593-611, 597-598)
void tst_Stepper::iconFades()
{
    SteppedScene scene(page(""));
    draw(scene);
    step(scene, 0)->setState(Step::Error);
    draw(scene);
    step(scene, 0)->setState(Step::Complete);
    draw(scene);
    const StepLook *shown = look(scene, 0);
    QCOMPARE(shown->triangleOpacity(), 1.0);
    // the triangle that goes keeps its mark, and the circle has the new one
    QCOMPARE(shown->triangleState(), Step::Error);
    QCOMPARE(shown->circleState(), Step::Complete);
    QVERIFY(!shown->isTriangleOnTop());
    scene.step(50);
    // the controller goes back: at 0.75
    QVERIFY(near(shown->triangleOpacity(), fastOutSlowIn(0.35 / 0.6), 0.005));
    QVERIFY(near(shown->circleOpacity(), 0.0));
    scene.step(50);
    QVERIFY(near(shown->triangleOpacity(), fastOutSlowIn(0.1 / 0.6), 0.005));
    QVERIFY(near(shown->circleOpacity(), 1 - fastOutSlowIn(0.5 / 0.6), 0.005));
    // and back again from there
    step(scene, 0)->setState(Step::Error);
    draw(scene);
    scene.step(40);
    QVERIFY(near(shown->triangleOpacity(), fastOutSlowIn(0.3 / 0.6), 0.005));
    QCOMPARE(shown->circleState(), Step::Complete);
    // a build that leaves the state ends it
    stepper(scene)->setProperty("currentStep", 1);
    draw(scene);
    QCOMPARE(shown->triangleOpacity(), 1.0);
    scene.step(300);
    draw(scene);
    QCOMPARE(runningClocks(), 0);
}

// S:540-542
void tst_Stepper::circleFades()
{
    SteppedScene scene(page(""));
    draw(scene);
    const StepLook *shown = look(scene, 0);
    const QColor from = shown->circleColor();
    const QColor to = scheme(scene, "primary");
    step(scene, 0)->setActive(true);
    draw(scene);
    QCOMPARE(shown->circleColor(), from);
    scene.step(80);
    QVERIFY(sameColor(shown->circleColor(), mix(from, to, fastOutSlowIn(0.4)), 2));
    scene.step(120);
    QCOMPARE(shown->circleColor(), to);
}

// S:759-763, 781-784
void tst_Stepper::textsFade()
{
    SteppedScene scene(page(""));
    draw(scene);
    const StepLook *shown = look(scene, 0);
    const QColor from = shown->titleColor();
    const QColor to("#f44336");
    step(scene, 0)->setState(Step::Error);
    draw(scene);
    scene.step(60);
    QVERIFY(sameColor(shown->titleColor(), mix(from, to, fastOutSlowIn(0.3)), 2));
    QVERIFY(sameColor(shown->labelColor(), mix(from, to, 0.3), 2));
    scene.step(140);
    QCOMPARE(shown->titleColor(), to);
    QCOMPARE(shown->labelColor(), to);
}

void tst_Stepper::otherThemeAtOnce()
{
    SteppedScene scene(page(""));
    draw(scene);
    scene.root()->setProperty("dark", true);
    scene.step(0);
    QCOMPARE(look(scene, 0)->titleColor(), scheme(scene, "onSurface"));
    QCOMPARE(look(scene, 0)->circleColor(), scheme(scene, "surface"));
}

// S:849-865
void tst_Stepper::opensAndCloses()
{
    SteppedScene scene(page(""));
    draw(scene);
    QQuickItem *item = stepper(scene);
    item->setProperty("currentStep", 1);
    draw(scene);
    const StepBody *closing = body(scene, 0);
    const StepBody *opening = body(scene, 1);
    QCOMPARE(closing->height(), 188.0);
    QCOMPARE(opening->height(), 0.0);
    QCOMPARE(closing->panel()->opacity(), 1.0);
    QCOMPARE(opening->panel()->opacity(), 0.0);
    // one clock for all that moves
    QCOMPARE(runningClocks(), 1);
    scene.step(100);
    const double half = fastOutSlowIn(0.5);
    QVERIFY(near(closing->height(), 188 * (1 - half), 0.5));
    QVERIFY(near(opening->height(), 148 * half, 0.5));
    QVERIFY(near(opening->panel()->opacity(), fastOutSlowIn(0.1 / 0.6), 0.005));
    QVERIFY(near(closing->panel()->opacity(), fastOutSlowIn(0.1 / 0.6), 0.005));
    QCOMPARE(closing->panel()->y(), 0.0);
    QVERIFY(closing->clip());
    QCOMPARE(opening->panel()->height(), 148.0);
    scene.step(100);
    scene.grab();
    QCOMPARE(closing->height(), 0.0);
    QCOMPARE(opening->height(), 148.0);
    QVERIFY(!closing->panel()->isVisible());
    QCOMPARE(item->height(), 3 * 72 + 148.0);
    draw(scene);
    QCOMPARE(runningClocks(), 0);
}

// The fade turns where it is, the height begins its 200 ms anew (flutter:
// widgets/animated_cross_fade.dart, rendering/animated_size.dart)
void tst_Stepper::turnsOnTheWay()
{
    SteppedScene scene(page(""));
    draw(scene);
    stepper(scene)->setProperty("currentStep", 1);
    draw(scene);
    scene.step(150);
    draw(scene);
    const StepBody *box = body(scene, 1);
    const double height = box->height();
    QVERIFY(near(box->panel()->opacity(), fastOutSlowIn(0.35 / 0.6), 0.005));
    stepper(scene)->setProperty("currentStep", 0);
    draw(scene);
    scene.step(30);
    QVERIFY(near(box->panel()->opacity(), fastOutSlowIn(0.2 / 0.6), 0.005));
    QVERIFY(near(box->height(), height * (1 - fastOutSlowIn(0.15)), 0.5));
    scene.step(140);
    QVERIFY(box->height() > 0);
    QVERIFY(!box->panel()->isVisible());
    scene.step(30);
    draw(scene);
    QCOMPARE(box->height(), 0.0);
}

// S:959-968, 988-992: the other content is there at once, and the height goes to it
void tst_Stepper::otherPanel()
{
    SteppedScene scene(page("type: Stepper.Horizontal"));
    draw(scene);
    stepper(scene)->setProperty("currentStep", 1);
    draw(scene);
    const StepBody *box = body(scene, 1);
    QCOMPARE(box->height(), 100.0);
    QVERIFY(!scene.find("c0")->isVisible());
    QVERIFY(scene.find("c1")->isVisible());
    // lower than the box: in its middle, and not cut
    QCOMPARE(box->panel()->y(), 20.0);
    QCOMPARE(box->panel()->opacity(), 1.0);
    QVERIFY(!box->clip());
    scene.step(100);
    QVERIFY(near(box->height(), 100 - 40 * fastOutSlowIn(0.5), 0.2));
    scene.step(100);
    draw(scene);
    QCOMPARE(box->height(), 60.0);
    stepper(scene)->setProperty("currentStep", 2);
    draw(scene);
    scene.step(40);
    QVERIFY(box->clip());
    QVERIFY(near(box->panel()->y(), (box->height() - 100) / 2));
    scene.step(160);
    draw(scene);
    QCOMPARE(box->height(), 100.0);
    QVERIFY(!box->clip());
}

// flutter: rendering/animated_size.dart:258-377
void tst_Stepper::heightFollows()
{
    StepHeight height;
    height.settle(100);
    QCOMPARE(height.layOut(100), 100.0);
    QCOMPARE(height.layOut(200), 100.0);
    // later rounds of the layout of one frame are one change
    QCOMPARE(height.layOut(220), 100.0);
    height.advance(20);
    QVERIFY(near(height.layOut(220), 100 + 120 * fastOutSlowIn(0.1), 0.2));
    // rests: a further change goes on from what is shown
    height.advance(20);
    const double shown = height.layOut(220);
    QCOMPARE(height.layOut(120), shown);
    // and one more in the frame after it is followed at once, until it rests
    height.advance(20);
    QCOMPARE(height.layOut(130), 130.0);
    height.advance(20);
    QCOMPARE(height.layOut(140), 140.0);
    height.advance(20);
    QCOMPARE(height.layOut(140), 140.0);
    QVERIFY(!height.isRunning());

    SteppedScene scene(page(""));
    draw(scene);
    scene.find("c0")->setImplicitHeight(200);
    draw(scene);
    QCOMPARE(body(scene, 0)->height(), 188.0);
    scene.step(200);
    draw(scene);
    QCOMPARE(body(scene, 0)->height(), 288.0);
}

void tst_Stepper::notSeen()
{
    SteppedScene scene(page("visible: false"));
    draw(scene);
    stepper(scene)->setProperty("currentStep", 1);
    step(scene, 0)->setState(Step::Error);
    QCOMPARE(body(scene, 1)->height(), 148.0);
    QCOMPARE(body(scene, 0)->height(), 0.0);
    QCOMPARE(look(scene, 0)->titleColor(), QColor("#f44336"));
    // the headers are placed by a Column, with the next layout
    draw(scene);
    QCOMPARE(stepper(scene)->implicitHeight(), 3 * 72 + 148.0);
}

// The item of a content is there from the begin on and stays (S:959-968)
void tst_Stepper::contentStays()
{
    SteppedScene scene(page(""));
    QPointer<QQuickItem> content = scene.find("c0");
    scene.find("field")->setProperty("text", "typed");
    stepper(scene)->setProperty("currentStep", 2);
    draw(scene);
    scene.step(300);
    draw(scene);
    QVERIFY(content);
    stepper(scene)->setProperty("currentStep", 0);
    draw(scene);
    scene.step(300);
    QCOMPARE(scene.find("field")->property("text").toString(), QString("typed"));
}

void tst_Stepper::otherType()
{
    SteppedScene scene(page("currentStep: 1"));
    draw(scene);
    stepper(scene)->setProperty("type", 1);
    draw(scene);
    const QQuickItem *item = stepper(scene);
    QCOMPARE(item->height(), 72.0 + 24 + 60 + 64 + 24);
    QCOMPARE(rect(scene.find("c1"), item), QRectF(24, 96, 352, 60));
    QVERIFY(scene.find("c1")->isVisible());
    stepper(scene)->setProperty("type", 0);
    draw(scene);
    QCOMPARE(item->height(), 3 * 72 + 148.0);
    QCOMPARE(rect(scene.find("c1"), item), QRectF(60, 144, 316, 60));
}

void tst_Stepper::stepsCome()
{
    SteppedScene scene(page("property Component more: Step { title: \"More\"\n"
                            "content: Item { implicitHeight: 10 } }\n"
                            "function add() { steps.push(more.createObject(stepper)) }"));
    draw(scene);
    QMetaObject::invokeMethod(stepper(scene), "add");
    draw(scene);
    QVERIFY(header(scene, 3));
    QCOMPARE(stepper(scene)->height(), 4 * 72 + 188.0);
    QVERIFY(part(header(scene, 2), "lineBelowItem"));
    QVERIFY(scene.find("c0")->isVisible());
}

static const QByteArray others =
        "property Component more: Step { title: \"New\"; content: Item { implicitHeight: 40 } }\n"
        "function put(count) { const all = []\n"
        "for (let i = 0; i < count; ++i) all.push(more.createObject(stepper))\n"
        "steps = all }\n"
        "function leave(count) { steps = Array.from(steps).slice(0, count) }";

void tst_Stepper::stepsReplaced_data()
{
    QTest::addColumn<int>("type");
    QTest::newRow("vertical") << 0;
    QTest::newRow("horizontal") << 1;
}

// As many others: a Repeater has another item in each place and the same count
void tst_Stepper::stepsReplaced()
{
    QFETCH(int, type);
    SteppedScene scene(page(others));
    stepper(scene)->setProperty("type", type);
    draw(scene);
    const QVariant three(3);
    QMetaObject::invokeMethod(stepper(scene), "put", Q_ARG(QVariant, three));
    draw(scene);
    scene.step(250);
    draw(scene);
    for (int i = 0; i < 3; ++i) {
        QVERIFY(header(scene, i));
        QCOMPARE(step(scene, i)->title(), QString("New"));
    }
    QVERIFY(body(scene, 0)->panel());
    QVERIFY(body(scene, 0)->panel()->isVisible());
    QVERIFY(part(stepper(scene), "controlsItem"));
    QVERIFY(!scene.find("c0")->isVisible());
    if (type == 0) {
        QCOMPARE(stepper(scene)->height(), 3 * 72 + 40 + 64 + 24.0);
        return;
    }
    QCOMPARE(stepper(scene)->height(), 72 + 24 + 40 + 64 + 24.0);
    // in their places, up to the padding at the end
    QCOMPARE(rect(header(scene, 0), stepper(scene)).left(), 24.0);
    QVERIFY(near(rect(header(scene, 2), stepper(scene)).right(), 376));
    for (int i = 0; i < 3; ++i) {
        const QQuickItem *ink = inkOf(scene, i);
        QVERIFY(ink);
        QCOMPARE(ink->property("tabRect").toRectF(),
                 rect(header(scene, i), part(stepper(scene), "background")));
    }
}

void tst_Stepper::stepsGo_data()
{
    stepsReplaced_data();
}

void tst_Stepper::stepsGo()
{
    QFETCH(int, type);
    for (const int left : { 2, 1, 0 }) {
        SteppedScene scene(page(others));
        stepper(scene)->setProperty("type", type);
        draw(scene);
        const QVariant count(left);
        QMetaObject::invokeMethod(stepper(scene), "leave", Q_ARG(QVariant, count));
        draw(scene);
        scene.step(250);
        draw(scene);
        QCOMPARE(header(scene, left), nullptr);
        if (left == 0)
            continue;
        QCOMPARE(step(scene, 0)->title(), QString("One"));
        QVERIFY(scene.find("c0")->isVisible());
        QCOMPARE(stepper(scene)->height(),
                 type == 0 ? left * 72 + 188.0 : 72 + 24 + 100 + 64 + 24.0);
        if (type == 0)
            QCOMPARE(part(header(scene, left - 1), "lineBelowItem"), nullptr);
        else
            QVERIFY(!lineIn(header(scene, left - 1))->isVisible());
    }
}

void tst_Stepper::oneStep()
{
    SteppedScene scene("Item { width: 400; height: 700; Stepper { objectName: \"stepper\"\n"
                       "width: 400; Theme.platform: Theme.IOS\n"
                       "Step { title: \"1\"; content: Item { implicitHeight: 100 } } } }");
    draw(scene);
    QCOMPARE(stepper(scene)->height(), 72 + 188.0);
    QCOMPARE(part(header(scene, 0), "lineAboveItem"), nullptr);
    QCOMPARE(part(header(scene, 0), "lineBelowItem"), nullptr);
    QVERIFY(!lineIn(body(scene, 0)->parentItem())->isVisible());
    stepper(scene)->setProperty("type", 1);
    draw(scene);
    QCOMPARE(header(scene, 0)->mapToItem(stepper(scene), QPointF()).x(), 24.0);
    QVERIFY(!lineIn(header(scene, 0))->isVisible());
}

// The source refuses it (S:240); here a list of an app may be empty for a while
void tst_Stepper::noStep()
{
    SteppedScene scene("Item { width: 400; height: 700; Stepper { objectName: \"stepper\"\n"
                       "width: 400; Theme.platform: Theme.IOS } }");
    draw(scene);
    QCOMPARE(stepper(scene)->height(), 0.0);
    QCOMPARE(header(scene, 0), nullptr);
    QCOMPARE(part(stepper(scene), "controlsItem"), nullptr);
    stepper(scene)->setProperty("type", 1);
    draw(scene);
    QCOMPARE(header(scene, 0), nullptr);
}

// S:849-865: what lies below a content that closes above the view goes up with it, not at once
void tst_Stepper::closesOutOfSight()
{
    SteppedScene scene(
            "Item { width: 400; height: 300; Theme.platform: Theme.IOS\n"
            "Flickable { objectName: \"view\"; anchors.fill: parent; clip: true\n"
            "contentHeight: stepper.height + 1000\n"
            "Stepper { id: stepper; objectName: \"stepper\"; width: 400\n"
            "Step { title: \"1\"; content: Item { implicitHeight: 300 } }\n"
            "Step { title: \"2\"; content: Item { implicitHeight: 300 } }\n"
            "Step { title: \"3\"; content: Item { implicitHeight: 300 } } } } }");
    draw(scene);
    // the first step ends at 72 + 388
    scene.find("view")->setProperty("contentY", 470);
    draw(scene);
    stepper(scene)->setProperty("currentStep", 2);
    draw(scene);
    QCOMPARE(body(scene, 0)->height(), 388.0);
    scene.step(100);
    QVERIFY(near(body(scene, 0)->height(), 388 * (1 - fastOutSlowIn(0.5)), 0.5));
    scene.step(150);
    draw(scene);
    QCOMPARE(body(scene, 0)->height(), 0.0);
}

void tst_Stepper::taps_data()
{
    QTest::addColumn<int>("type");
    QTest::newRow("vertical") << 0;
    QTest::newRow("horizontal") << 1;
}

void tst_Stepper::taps()
{
    QFETCH(int, type);
    SteppedScene scene(page(""));
    stepper(scene)->setProperty("type", type);
    step(scene, 1)->setState(Step::Disabled);
    draw(scene);
    tap(scene, m_touch, header(scene, 2));
    tap(scene, m_touch, header(scene, 1));
    tap(scene, m_touch, header(scene, 0));
    QCOMPARE(scene.root()->property("taps").value<QList<int>>(), (QList<int> { 2, 0 }));
    // the app's to change
    QCOMPARE(stepper(scene)->property("currentStep").toInt(), 0);
}

void tst_Stepper::keys()
{
    SteppedScene scene(page(""));
    step(scene, 1)->setState(Step::Disabled);
    draw(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(header(scene, 0)->hasActiveFocus());
    QTest::keyClick(window, Qt::Key_Space);
    QTest::keyClick(window, Qt::Key_Return);
    QTest::keyClick(window, Qt::Key_Enter);
    QCOMPARE(scene.root()->property("taps").value<QList<int>>(), (QList<int> { 0, 0, 0 }));
    const QQuickItem *controls = part(stepper(scene), "controlsItem");
    for (int i = 0; i < 4 && !part(controls, "continueItem")->hasActiveFocus(); ++i)
        QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(part(controls, "continueItem")->hasActiveFocus());
    QTest::keyClick(window, Qt::Key_Return);
    QCOMPARE(scene.root()->property("continues").toInt(), 1);
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(part(controls, "cancelItem")->hasActiveFocus());
    // over the disabled step to the last one
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(header(scene, 2)->hasActiveFocus());
}

// S:627-703
void tst_Stepper::controls()
{
    SteppedScene scene(page(""));
    draw(scene);
    const QQuickItem *controls = part(stepper(scene), "controlsItem");
    QQuickItem *next = part(controls, "continueItem");
    QQuickItem *cancel = part(controls, "cancelItem");
    tap(scene, m_touch, next);
    tap(scene, m_touch, cancel);
    tap(scene, m_touch, cancel);
    QCOMPARE(scene.root()->property("continues").toInt(), 1);
    QCOMPARE(scene.root()->property("cancels").toInt(), 2);
    const auto color = [](const QQuickItem *item, const char *name) {
        return item->property(name).value<QColor>();
    };
    QCOMPARE(color(next, "foregroundColor"), scheme(scene, "onPrimary"));
    QCOMPARE(color(next, "backgroundColor"), scheme(scene, "primary"));
    QCOMPARE(color(next, "overlayColor"), scheme(scene, "primary"));
    QCOMPARE(color(cancel, "foregroundColor"), QColor("#8a000000"));
    QCOMPARE(part(next, "background")->property("radius").toReal(), 2.0);
    QCOMPARE(part(next, "background")->height(), 40.0);
    scene.root()->setProperty("dark", true);
    scene.step(0);
    QCOMPARE(color(next, "foregroundColor"), scheme(scene, "onSurface"));
    QCOMPARE(color(next, "backgroundColor").alpha(), 0);
    QCOMPARE(color(cancel, "foregroundColor"), QColor("#b3ffffff"));

    // where the source has no callback
    stepper(scene)->setProperty("continueEnabled", false);
    stepper(scene)->setProperty("cancelEnabled", false);
    QVERIFY(!next->isEnabled());
    QVERIFY(!cancel->isEnabled());
    QCOMPARE(part(next, "background")->property("color").value<QColor>().alpha(), 0);
    tap(scene, m_touch, next);
    QCOMPARE(scene.root()->property("continues").toInt(), 1);
}

void tst_Stepper::ownControls()
{
    SteppedScene scene(page("controls: Item { required property int stepIndex\n"
                            "implicitHeight: 30 }"));
    const QQuickItem *item = stepper(scene);
    QCOMPARE(item->height(), 3 * 72 + 100 + 30 + 24.0);
    QCOMPARE(part(item, "controlsItem")->property("stepIndex").toInt(), 0);
    stepper(scene)->setProperty("currentStep", 2);
    draw(scene);
    QCOMPARE(part(item, "controlsItem")->property("stepIndex").toInt(), 2);
    stepper(scene)->setProperty("type", 1);
    draw(scene);
    QCOMPARE(part(item, "controlsItem")->property("stepIndex").toInt(), 2);
    stepper(scene)->setProperty("currentStep", 1);
    QCOMPARE(part(item, "controlsItem")->property("stepIndex").toInt(), 1);
}

// flutter: widgets/animated_cross_fade.dart:382
void tst_Stepper::closingTakesNoPress()
{
    SteppedScene scene(page(""));
    draw(scene);
    const QQuickItem *next = part(part(stepper(scene), "controlsItem"), "continueItem");
    const QPoint point = next->mapToScene(QPointF(10, 10)).toPoint();
    stepper(scene)->setProperty("currentStep", 1);
    draw(scene);
    scene.step(10);
    QTest::mouseClick(next->window(), Qt::LeftButton, {}, point);
    QTest::touchEvent(next->window(), m_touch).press(0, point);
    QTest::touchEvent(next->window(), m_touch).release(0, point);
    QCOMPARE(scene.root()->property("continues").toInt(), 0);
    QVERIFY(scene.root()->property("taps").value<QList<int>>().isEmpty());
    // and back on the way: it takes them again
    stepper(scene)->setProperty("currentStep", 0);
    draw(scene);
    scene.step(300);
    draw(scene);
    QTest::mouseClick(next->window(), Qt::LeftButton, {}, point);
    QCOMPARE(scene.root()->property("continues").toInt(), 1);
}

void tst_Stepper::focusGoesToTheHeader_data()
{
    QTest::addColumn<int>("type");
    QTest::addColumn<int>("to");
    QTest::addColumn<bool>("disabled");
    for (const int type : { 0, 1 }) {
        for (const int to : { 1, 2 }) {
            for (const bool disabled : { false, true })
                QTest::addRow("%s, to %d%s", type ? "horizontal" : "vertical", to,
                              disabled ? ", disabled" : "")
                        << type << to << disabled;
        }
    }
}

// To the header of the step whose content goes, and to none where that one is disabled
void tst_Stepper::focusGoesToTheHeader()
{
    QFETCH(int, type);
    QFETCH(int, to);
    QFETCH(bool, disabled);
    SteppedScene scene(page(""));
    stepper(scene)->setProperty("type", type);
    if (disabled)
        step(scene, 0)->setState(Step::Disabled);
    draw(scene);
    scene.root()->window()->requestActivate();
    scene.find("field")->forceActiveFocus();
    QVERIFY(scene.find("field")->hasActiveFocus());
    stepper(scene)->setProperty("currentStep", to);
    draw(scene);
    QVERIFY(!scene.find("field")->hasFocus());
    const QQuickItem *focused = scene.root()->window()->activeFocusItem();
    for (int i = 0; i < 3; ++i)
        QCOMPARE(focused == header(scene, i), i == 0 && !disabled);
}

// S:885-889
void tst_Stepper::scrollsToTheStep()
{
    SteppedScene scene(
            "Item { id: page; width: 400; height: 300; Theme.platform: Theme.IOS\n"
            "Flickable { objectName: \"view\"; anchors.fill: parent\n"
            "contentHeight: 50 + stepper.height\n"
            "Stepper { id: stepper; objectName: \"stepper\"; y: 50; width: page.width\n"
            "Step { title: \"1\"; content: Item { implicitHeight: 300 } }\n"
            "Step { title: \"2\"; content: Item { implicitHeight: 300 } }\n"
            "Step { title: \"3\"; content: Item { implicitHeight: 300 } } } } }");
    draw(scene);
    QQuickItem *view = scene.find("view");
    view->setProperty("contentY", 250);
    draw(scene);
    // the header of the first step is out of the view: its click alone
    QMetaObject::invokeMethod(header(scene, 0), "click");
    scene.step(0);
    scene.step(100);
    QVERIFY(near(view->property("contentY").toReal(), 250 - 200 * fastOutSlowIn(0.5), 1.0));
    scene.step(150);
    QCOMPARE(view->property("contentY").toReal(), 50.0);
    // the last one as far as the view goes: 50 + 3 * 72 + 388 - 300
    QMetaObject::invokeMethod(header(scene, 2), "click");
    scene.step(0);
    scene.step(250);
    QCOMPARE(view->property("contentY").toReal(), 354.0);
}

void tst_Stepper::contentIsDragged_data()
{
    QTest::addColumn<bool>("finger");
    QTest::newRow("a finger") << true;
    QTest::newRow("a mouse") << false;
}

// The content of a horizontal stepper that is higher than its room follows a finger and not a
// mouse, which the source's scrollables do not listen to (flutter 3.47.9:
// widgets/scroll_configuration.dart:29-38, 120)
void tst_Stepper::contentIsDragged()
{
    QFETCH(bool, finger);
    SteppedScene scene(page("type: Stepper.Horizontal; height: 150"));
    QVERIFY(scene.isValid());
    draw(scene);
    QQuickItem *view = contentView(stepper(scene));
    QVERIFY(view);
    QVERIFY(view->property("contentHeight").toReal() > view->height() + 40);
    QQuickWindow *window = scene.root()->window();
    QPoint point = view->mapToScene(view->boundingRect().center()).toPoint();
    if (finger)
        QTest::touchEvent(window, m_touch).press(0, point);
    else
        QTest::mousePress(window, Qt::LeftButton, {}, point);
    for (int i = 0; i < 6; ++i) {
        point.ry() -= 10;
        if (finger)
            QTest::touchEvent(window, m_touch).move(0, point);
        else
            QTest::mouseMove(window, point);
        // Qt Quick holds a finger's moves back until the window draws
        QSignalSpy drawn(window, &QQuickWindow::afterAnimating);
        window->update();
        QVERIFY(drawn.wait(5000));
        scene.step(16);
    }
    QCOMPARE(view->property("contentY").toReal() > 0, finger);
    if (finger)
        QTest::touchEvent(window, m_touch).release(0, point);
    else
        QTest::mouseRelease(window, Qt::LeftButton, {}, point);
}

// material.dart:622: what the ink paints ends with the header
void tst_Stepper::inkStaysOnTheHeader()
{
    SteppedScene scene(page("type: Stepper.Horizontal; headerHorizontalPadding: 0"));
    step(scene, 0)->setTitle("I");
    step(scene, 0)->setSubtitle({});
    step(scene, 2)->setTitle("I");
    draw(scene);
    // narrower than the circle of 70
    QVERIFY(header(scene, 0)->width() < 70);
    QVERIFY(inkOf(scene, 0)->clip());
    QVERIFY(!inkOf(scene, 1)->clip());
    QVERIFY(inkOf(scene, 2)->clip());
    // a header lower than the circle
    stepper(scene)->setProperty("stepIconHeight", 24);
    draw(scene);
    QVERIFY(inkOf(scene, 1)->clip());
}

// The ink of a horizontal step is on the header (S:911; material.dart:443)
void tst_Stepper::ink()
{
    SteppedScene scene(page("type: Stepper.Horizontal"));
    if (!scene.drawsShaders())
        QSKIP("the ink is a shader");
    draw(scene);
    const QQuickItem *tab = header(scene, 0);
    const QPoint point = tab->mapToScene(tab->boundingRect().center()).toPoint();
    QTest::mousePress(tab->window(), Qt::LeftButton, {}, point);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(400);
    const QImage image = scene.grab();
    const QColor rest = SteppedScene::colorAt(image, 390, 5);
    QVERIFY(SteppedScene::colorAt(image, point.x() + 5, point.y() - 32).lightness()
            < rest.lightness());
    QTest::mouseRelease(tab->window(), Qt::LeftButton, {}, point);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_Stepper>(argc, argv);
}

#include "tst_stepper.moc"
