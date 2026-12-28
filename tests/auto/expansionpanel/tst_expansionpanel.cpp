// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "expansionpanel/expansionpanelframe.h"
#include "expansionpanel/expansionpanelslayout.h"

#include <QtCore/QAbstractAnimation>
#include <QtCore/QEasingCurve>
#include <QtCore/QPointer>
#include <QtCore/QRegularExpression>
#include <QtGui/QPointingDevice>
#include <QtQml/QQmlProperty>
#include <QtQuick/QQuickWindow>

#include <algorithm>
#include <cmath>

using Material3::ExpansionPanelFrame;
using Material3::ExpansionPanelMotion;
using Material3::ExpansionPanelsLayout;

// ExpansionPanelList and ExpansionPanel (expansion_panel.dart, mergeable_material.dart,
// expand_icon.dart): the places and sizes at rest and at moments between, on the test's own clock
// (ink/steppedscene.h); who has the state; the taps, the keys and the focus. For assistive
// technology: tst_expansionpaneltold.cpp.
class tst_ExpansionPanel : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void places();
    void header();
    void colors_data();
    void colors();
    void ownColors();
    void pieces();
    void opens();
    void closes();
    void turnsOnTheWay();
    void animationDuration();
    void noDuration();
    void neighbors();
    void dividers();
    void otherDividerColor();
    void bodyOfAnotherHeight();
    void bodyThatGrows();
    void headerPadding();
    void taps_data();
    void taps();
    void theAppsModel();
    void radio();
    void radioSwitched();
    void sameValues();
    void unknownElevation();
    void removedInTheMiddle();
    void addedAtTheEnd();
    void hiddenPanel();
    void removedByItsHandler();
    void goesOnTheWay();
    void bodyStays();
    void bodyTakesNothingWhileItGoes();
    void positionerInABody();
    void focusGoesToTheArrow();
    void noStopInABodyThatGoes();
    void noFocusForABodyThatGoes();
    void bodyIsLeftAsItWas();
    void keys_data();
    void keys();
    void pressColors_data();
    void pressColors();
    void hoverOfTheArrow();
    void mirrored();
    void openWhenMade();
    void notSeen_data();
    void notSeen();
    void hiddenOnTheWay();
    void expressive();
    void exposureLostOnTheWay();
    void changedWhileCovered();
    void shownTogether();
    void nestedLists();
    void listInAListCloses();
    void reusedRow();
    void insertedAndMoved();
    void replacedAndEmptied();
    void valuesThatShift();
    void widthThatComes();
    void bodyAsOnePicture();
    void otherPlatformAndTextScale();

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

// The next frame is drawn, and what begins with it is on the clock
static void draw(SteppedScene &scene)
{
    scene.grab();
    scene.step(0);
}

// One frame after a change, as a screen has it: until then a second change of a body's height is
// one of the next frame, which the source follows and does not animate
// (flutter: rendering/animated_size.dart, _layoutChanged())
static void nextFrame(SteppedScene &scene)
{
    scene.step(10);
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

// Curves.fastOutSlowIn as Qt solves it, exactly; the source ends its search within 0.001 of the
// time
static double curve(double t)
{
    QEasingCurve curve(QEasingCurve::BezierSpline);
    curve.addCubicBezierSegment({ 0.4, 0.0 }, { 0.2, 1.0 }, { 1.0, 1.0 });
    return curve.valueForProgress(std::clamp(t, 0.0, 1.0));
}

// What the source's test has as header and body (test/expansion_panel_test.dart:318)
static QByteArray panel(const QByteArray &more = {},
                        const QByteArray &body = "Item { implicitHeight: 100 }",
                        const QByteArray &header = "Item { implicitHeight: 12 }")
{
    return "ExpansionPanel { " + more + "\nheader: " + header + "\nbody: " + body + " }\n";
}

static QByteArray page(const QByteArray &panels, const QByteArray &more = {})
{
    return "Rectangle { id: page; width: 360; height: 600; color: \"white\"\n"
           "property bool dark: false; property bool rtl: false; property string calls\n"
           "property int taps: 0; property int others: 0; property string states\n"
           "function told(index, expanded) {\n"
           "calls += index + (expanded ? \"+\" : \"-\")\n"
           "states += list.children.filter(child => child.expanded !== undefined)\n"
           ".map(child => child.expanded ? \"o\" : \"c\").join(\"\") + \" \" }\n"
           "Theme.brightness: page.dark ? Theme.Dark : Theme.Light\n"
           "Theme.platform: Theme.IOS\n"
           "LayoutMirroring.enabled: page.rtl; LayoutMirroring.childrenInherit: true\n"
           "ExpansionPanelList { id: list; objectName: \"list\"; width: 360\n"
           "onToggled: (index, expanded) => page.told(index, expanded)\n"
            + more + "\n" + panels + " } }";
}

static ExpansionPanelsLayout *listOf(const SteppedScene &scene)
{
    return scene.find<ExpansionPanelsLayout>(QStringLiteral("list"));
}

static ExpansionPanelFrame *panelAt(const SteppedScene &scene, int index)
{
    QList<ExpansionPanelFrame *> found;
    const auto children = listOf(scene)->childItems();
    for (QQuickItem *child : children) {
        if (auto *panel = qobject_cast<ExpansionPanelFrame *>(child))
            found.append(panel);
    }
    return found.value(index);
}

static QQuickItem *part(const QQuickItem *item, const char *name)
{
    return item->property(name).value<QQuickItem *>();
}

static QString calls(const SteppedScene &scene)
{
    return scene.root()->property("calls").toString();
}

// The arrow turns about its own middle, which is that of its button, and by this share of a turn.
// ButtonContent has another origin for the transformations of its icon.
static bool arrowIsTurned(const SteppedScene &scene, int index, double turns, double tolerance)
{
    const QQuickItem *button = part(panelAt(scene, index), "expandIconItem");
    const QQuickItem *glyph = part(button, "iconItem");
    const QPointF middle = button->mapToScene({ button->width() / 2, button->height() / 2 });
    const auto at = [glyph](double x, double y) {
        return glyph->mapToScene({ glyph->width() * x, glyph->height() * y });
    };
    const QPointF right = at(1, 0.5) - at(0, 0.5);
    double angle = std::atan2(right.y(), right.x()) / (2 * M_PI);
    if (angle < -tolerance)
        angle += 1;
    return near(at(0.5, 0.5).x(), middle.x()) && near(at(0.5, 0.5).y(), middle.y())
            && near(angle, turns, tolerance);
}

// The box of the body in the list
static QRectF bodyRect(const SteppedScene &scene, int index)
{
    const QQuickItem *box = part(panelAt(scene, index), "bodyItem");
    return { box->mapToItem(listOf(scene), QPointF()), box->size() };
}

static QList<QQuickItem *> shadows(const SteppedScene &scene)
{
    QList<QQuickItem *> found;
    const auto children = listOf(scene)->childItems();
    for (QQuickItem *child : children) {
        if (child->isVisible() && child->z() < 0)
            found.append(child);
    }
    return found;
}

static void tap(QPointingDevice *touch, const QQuickItem *item)
{
    QQuickWindow *window = item->window();
    const QPoint at = item->mapToScene({ item->width() / 2, item->height() / 2 }).toPoint();
    QTest::touchEvent(window, touch).press(0, at, window);
    QTest::touchEvent(window, touch).release(0, at, window);
    // the next one is no second tap of a double tap
    QTest::qWait(5);
}

void tst_ExpansionPanel::initTestCase()
{
    m_touch = QTest::createTouchDevice();
    SteppedScene scene("Item { width: 10; height: 10 }");
    QVERIFY(scene.isValid());
    (void)QTest::qWaitFor([] {
        return QGuiApplication::applicationState() == Qt::ApplicationActive;
    }, 1000);
}

// A clock whose last client went with the scene before stops with its next tick
void tst_ExpansionPanel::init()
{
    QCoreApplication::processEvents();
    // the first tick of one that was just started has no time in it, and an ink of the scene
    // before may have a little left
    for (int i = 0; i < 5 && runningClocks() > 0; ++i)
        steppedAnimationDriver()->advanceBy(100);
    QCOMPARE(runningClocks(), 0);
}

// The numbers of the source's own test (test/expansion_panel_test.dart:362-376, 451-459)
void tst_ExpansionPanel::places()
{
    SteppedScene scene(page(panel() + panel() + panel()));
    QVERIFY(scene.isValid());
    draw(scene);
    QCOMPARE(bodyRect(scene, 0), QRectF(0, 48, 360, 0));
    QCOMPARE(bodyRect(scene, 1), QRectF(0, 97, 360, 0));
    QCOMPARE(bodyRect(scene, 2), QRectF(0, 146, 360, 0));
    QCOMPARE(listOf(scene)->height(), 146.0);
    // the two halves of a divider belong to the slices (mergeable_material.dart:554-574)
    QCOMPARE(panelAt(scene, 1)->y(), 48.5);
    QCOMPARE(panelAt(scene, 1)->height(), 49.0);
    QCOMPARE(runningClocks(), 0);

    panelAt(scene, 2)->setExpanded(true);
    draw(scene);
    nextFrame(scene);
    scene.step(195);
    QCOMPARE(runningClocks(), 0);
    QCOMPARE(bodyRect(scene, 0), QRectF(0, 48, 360, 0));
    QCOMPARE(bodyRect(scene, 1), QRectF(0, 97, 360, 0));
    QCOMPARE(bodyRect(scene, 2), QRectF(0, 48 + 1 + 48 + 16 + 16 + 48 + 16, 360, 100));
    QCOMPARE(listOf(scene)->height(), 293.0);
}

// The header has the width up to the arrow (test/expansion_panel_test.dart:1521: 744 of 800),
// the arrow 48 and 8 behind it; a header that is higher than 48 has the arrow in its middle
void tst_ExpansionPanel::header()
{
    SteppedScene scene(page(panel("expanded: true") + panel({}, "Item { }",
                                                            "Item { implicitHeight: 88 }")));
    QVERIFY(scene.isValid());
    draw(scene);
    const auto *first = panelAt(scene, 0);
    QCOMPARE(first->header()->width(), 304.0);
    QCOMPARE(first->header()->position(), QPointF(0, 16));
    QCOMPARE(part(first, "headerItem")->size(), QSizeF(360, 80));
    const auto *arrow = part(first, "expandIconItem");
    QCOMPARE(arrow->size(), QSizeF(48, 48));
    QCOMPARE(arrow->position(), QPointF(304, 16));
    QCOMPARE(part(arrow, "iconItem")->size(), QSizeF(24, 24));
    QCOMPARE(part(arrow, "iconItem")->property("name").toString(), QStringLiteral("expand_more"));
    QVERIFY(arrowIsTurned(scene, 0, 0.5, 1e-4));

    const auto *second = panelAt(scene, 1);
    QCOMPARE(second->header()->position(), QPointF(0, 0));
    QCOMPARE(part(second, "headerItem")->height(), 88.0);
    QCOMPARE(part(second, "expandIconItem")->y(), 20.0);
    QVERIFY(arrowIsTurned(scene, 1, 0, 1e-4));
    // the height of the header is followed at once
    second->header()->setImplicitHeight(60);
    draw(scene);
    QCOMPARE(part(second, "headerItem")->height(), 60.0);
    QCOMPARE(runningClocks(), 0);
}

void tst_ExpansionPanel::colors_data()
{
    QTest::addColumn<bool>("dark");
    QTest::addColumn<QColor>("arrow");
    // Colors.black54 and Colors.white60 (expand_icon.dart:176-179)
    QTest::newRow("light") << false << QColor("#8a000000");
    QTest::newRow("dark") << true << QColor("#99ffffff");
}

void tst_ExpansionPanel::colors()
{
    QFETCH(bool, dark);
    QFETCH(QColor, arrow);
    SteppedScene scene(page(panel() + panel() + panel("expanded: true"),
                            "readonly property color surface: Theme.colorScheme.surface\n"
                            "readonly property color line: Theme.colorScheme.outlineVariant"));
    QVERIFY(scene.isValid());
    scene.root()->setProperty("dark", dark);
    draw(scene);
    scene.step(205);
    const auto *list = listOf(scene);
    const QColor surface = list->property("surface").value<QColor>();
    const QColor line = list->property("line").value<QColor>();
    for (int i = 0; i < 3; ++i) {
        QCOMPARE(part(panelAt(scene, i), "background")->property("color").value<QColor>(),
                 surface);
        QCOMPARE(part(part(panelAt(scene, i), "expandIconItem"), "iconItem")
                         ->property("color")
                         .value<QColor>(),
                 arrow);
    }
    QCOMPARE(panelAt(scene, 0)->bottomDividerColor(), line);
    QCOMPARE(panelAt(scene, 1)->topDividerColor(), line);
    const QImage image = scene.grab();
    QCOMPARE(SteppedScene::colorAt(image, 180, 20), surface);
    // the two halves of the line share one pixel of this window at the scale 1, and neither fills
    // it; the pictures of the reference are at 3
    QVERIFY(sameColor(SteppedScene::colorAt(image, 180, 48.5),
                      QColor::fromRgbF((line.redF() + surface.redF()) / 2,
                                       (line.greenF() + surface.greenF()) / 2,
                                       (line.blueF() + surface.blueF()) / 2),
                      2));
    // the gap shows what is behind the list, but for the shadows, which this may draw
    if (!scene.drawsShaders())
        QCOMPARE(SteppedScene::colorAt(image, 180, 105), QColor(Qt::white));
}

void tst_ExpansionPanel::ownColors()
{
    SteppedScene scene(page(panel("backgroundColor: \"#ff0000\"") + panel(),
                            "dividerColor: \"#00ff00\"; expandIconColor: \"#0000ff\""));
    QVERIFY(scene.isValid());
    draw(scene);
    const QImage image = scene.grab();
    QCOMPARE(SteppedScene::colorAt(image, 180, 20), QColor("#ff0000"));
    QCOMPARE(panelAt(scene, 0)->bottomDividerColor(), QColor("#00ff00"));
    QCOMPARE(panelAt(scene, 1)->topDividerColor(), QColor("#00ff00"));
    QCOMPARE(part(part(panelAt(scene, 0), "expandIconItem"), "iconItem")
                     ->property("color")
                     .value<QColor>(),
             QColor("#0000ff"));
}

// A shadow for every piece between two gaps, and the corners of 2 at its ends
void tst_ExpansionPanel::pieces()
{
    SteppedScene scene(page(panel() + panel() + panel("expanded: true") + panel()));
    QVERIFY(scene.isValid());
    draw(scene);
    const auto found = shadows(scene);
    QCOMPARE(found.size(), 3);
    QCOMPARE(found.at(0)->position(), QPointF(0, 0));
    QCOMPARE(found.at(0)->size(), QSizeF(360, 97));
    QCOMPARE(found.at(1)->position(), QPointF(0, 113));
    QCOMPARE(found.at(1)->size(), QSizeF(360, 180));
    QCOMPARE(found.at(2)->position(), QPointF(0, 309));
    QCOMPARE(found.at(2)->size(), QSizeF(360, 48));
    for (const QQuickItem *shadow : found) {
        QCOMPARE(shadow->property("elevation").toDouble(), 2.0);
        QCOMPARE(shadow->property("radius").toDouble(), 2.0);
        QCOMPARE(shadow->property("color").value<QColor>(), QColor(Qt::black));
    }
    const QList<QPointF> radii { { 2, 0 }, { 0, 2 }, { 2, 2 }, { 2, 2 } };
    for (int i = 0; i < 4; ++i) {
        const auto *surface = part(panelAt(scene, i), "background");
        QCOMPARE(surface->property("topLeftRadius").toDouble(), radii.at(i).x());
        QCOMPARE(surface->property("bottomRightRadius").toDouble(), radii.at(i).y());
    }
    panelAt(scene, 2)->setExpanded(false);
    draw(scene);
    scene.step(100);
    QCOMPARE(shadows(scene).size(), 3);
    scene.step(105);
    QCOMPARE(shadows(scene).size(), 1);
    QCOMPARE(shadows(scene).constFirst()->size(), QSizeF(360, 195));
}

// What the second of three panels shows at a value of its controllers, from 0, closed, to 1; the
// ways of the margin, the height and the dividers begin at their own end
static bool shows(SteppedScene &scene, double value, bool opening)
{
    const double way = opening ? curve(value) : 1 - curve(1 - value);
    const double back = curve(value);
    const auto *panel = panelAt(scene, 1);
    const auto *next = panelAt(scene, 2);
    const double line = 0.5 * (1 - way);
    return near(part(panel, "headerItem")->height(), 48 + 32 * way, 0.15)
            && near(panel->header()->y(), 16 * way, 0.1)
            && near(part(panel, "bodyItem")->height(), 100 * way, 0.4)
            && near(panel->body()->height(), 100, 0)
            && near(panel->bodyOpacity(), curve((value - 0.4) / 0.6), 0.006)
            && arrowIsTurned(scene, 1, 0.5 * back, 0.002)
            && near(panel->topRadius(), 2 * back, 0.01)
            && near(panel->topDividerWidth(), line, 0.003)
            && near(panel->bottomDividerWidth(), line, 0.003)
            // the gaps before and after it
            && near(panel->y(), 48 + line + 16 * back, 0.1)
            && near(next->y() - panel->y() - panel->height(), 16 * back, 0.1);
}

void tst_ExpansionPanel::opens()
{
    SteppedScene scene(page(panel() + panel() + panel()));
    QVERIFY(scene.isValid());
    draw(scene);
    panelAt(scene, 1)->setExpanded(true);
    draw(scene);
    QVERIFY(shows(scene, 0, true));
    int time = 0;
    for (const int step : { 30, 50, 20, 50, 45 }) {
        time += step;
        scene.step(step);
        QVERIFY(shows(scene, time / 200.0, true));
        QCOMPARE(runningClocks(), 1);
    }
    scene.step(5);
    QVERIFY(shows(scene, 1, true));
    QCOMPARE(runningClocks(), 0);
}

void tst_ExpansionPanel::closes()
{
    SteppedScene scene(page(panel() + panel("expanded: true") + panel()));
    QVERIFY(scene.isValid());
    draw(scene);
    panelAt(scene, 1)->setExpanded(false);
    draw(scene);
    int time = 0;
    for (const int step : { 30, 50, 20, 50, 45 }) {
        time += step;
        scene.step(step);
        QVERIFY(shows(scene, 1 - time / 200.0, false));
    }
    scene.step(5);
    QVERIFY(shows(scene, 0, false));
    QVERIFY(!part(panelAt(scene, 1), "bodyItem")->isVisible());
    QCOMPARE(runningClocks(), 0);
}

// The gaps, the arrow and the opacity go back the way they came, the margin, the height and the
// dividers take the whole time again
void tst_ExpansionPanel::turnsOnTheWay()
{
    SteppedScene scene(page(panel() + panel() + panel()));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *panel = panelAt(scene, 1);
    panel->setExpanded(true);
    draw(scene);
    nextFrame(scene);
    scene.step(110);
    const double height = part(panel, "bodyItem")->height();
    const double margin = panel->header()->y();
    const double line = panel->topDividerWidth();
    QVERIFY(near(height, 100 * curve(0.6), 0.4));
    panel->setExpanded(false);
    draw(scene);
    QCOMPARE(part(panel, "bodyItem")->height(), height);
    QCOMPARE(panel->header()->y(), margin);
    QVERIFY(near(panel->topRadius(), 2 * curve(0.6)));
    scene.step(100);
    QVERIFY(near(part(panel, "bodyItem")->height(), height * (1 - curve(0.5)), 0.4));
    QVERIFY(near(panel->header()->y(), margin * (1 - curve(0.5)), 0.1));
    QVERIFY(near(panel->topDividerWidth(), line + (0.5 - line) * curve(0.5), 0.003));
    QVERIFY(near(panel->topRadius(), 2 * curve(0.1)));
    QVERIFY(near(panel->iconTurns(), 0.5 * curve(0.1)));
    QCOMPARE(panel->bodyOpacity(), 0.0);
    scene.step(25);
    // 120 ms there and 120 back
    QCOMPARE(panel->topRadius(), 0.0);
    QCOMPARE(panel->iconTurns(), 0.0);
    QVERIFY(part(panel, "bodyItem")->height() > 0);
    QCOMPARE(runningClocks(), 1);
    scene.step(80);
    QCOMPARE(part(panel, "bodyItem")->height(), 0.0);
    QCOMPARE(runningClocks(), 0);
}

// It is that of the header and the body, and of nothing else (expansion_panel.dart:438, 479)
void tst_ExpansionPanel::animationDuration()
{
    SteppedScene scene(page(panel() + panel() + panel(), "animationDuration: 1000"));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *panel = panelAt(scene, 1);
    panel->setExpanded(true);
    draw(scene);
    scene.step(200);
    QCOMPARE(panel->topRadius(), 2.0);
    QCOMPARE(panel->topDividerWidth(), 0.0);
    QCOMPARE(panel->iconTurns(), 0.5);
    QCOMPARE(panel->y(), 64.0);
    QVERIFY(near(panel->header()->y(), 16 * curve(0.2), 0.1));
    QVERIFY(near(part(panel, "bodyItem")->height(), 100 * curve(0.2), 0.4));
    QCOMPARE(panel->bodyOpacity(), 0.0);
    scene.step(500);
    QVERIFY(near(panel->bodyOpacity(), curve(0.5), 0.006));
    // turned around: the height is where it was, and so is what comes after it
    // (test/expansion_panel_test.dart:418-425)
    const QRectF before = bodyRect(scene, 1);
    panel->setExpanded(false);
    draw(scene);
    QCOMPARE(bodyRect(scene, 1), before);
    nextFrame(scene);
    scene.step(995);
    QCOMPARE(runningClocks(), 0);
    QCOMPARE(bodyRect(scene, 1), QRectF(0, 97, 360, 0));
}

void tst_ExpansionPanel::noDuration()
{
    SteppedScene scene(page(panel() + panel() + panel(), "animationDuration: 0"));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *panel = panelAt(scene, 1);
    panel->setExpanded(true);
    draw(scene);
    QCOMPARE(part(panel, "bodyItem")->height(), 100.0);
    QCOMPARE(panel->header()->y(), 16.0);
    QCOMPARE(panel->bodyOpacity(), 1.0);
    // the gaps go on taking their time
    QCOMPARE(panel->topRadius(), 0.0);
    scene.step(100);
    QVERIFY(near(panel->topRadius(), 2 * curve(0.5)));
    scene.step(105);
    QCOMPARE(runningClocks(), 0);
}

// Between two open panels is one gap, which stays when one of them closes; a gap that closes
// turns around when it is wanted again
void tst_ExpansionPanel::neighbors()
{
    SteppedScene scene(page(panel("expanded: true") + panel("expanded: true") + panel()));
    QVERIFY(scene.isValid());
    draw(scene);
    const auto gap = [&scene](int after) {
        const auto *panel = panelAt(scene, after);
        return panelAt(scene, after + 1)->y() - panel->y() - panel->height();
    };
    QCOMPARE(gap(0), 16.0);
    QCOMPARE(gap(1), 16.0);
    panelAt(scene, 1)->setExpanded(false);
    draw(scene);
    scene.step(60);
    QVERIFY(near(gap(0), 16));
    QVERIFY(near(gap(1), 16 * curve(0.7), 0.1));
    panelAt(scene, 2)->setExpanded(true);
    draw(scene);
    scene.step(20);
    QVERIFY(near(gap(1), 16 * curve(0.8), 0.1));
    scene.step(200);
    QCOMPARE(gap(1), 16.0);
    listOf(scene)->setMaterialGapSize(30);
    draw(scene);
    QCOMPARE(gap(0), 30.0);
    QCOMPARE(gap(1), 30.0);
    QCOMPARE(runningClocks(), 0);
}

// From nothing, a transparent black, to the color (flutter: painting/borders.dart:277-296)
void tst_ExpansionPanel::dividers()
{
    SteppedScene scene(page(panel() + panel("expanded: true"), "dividerColor: \"#ff0000\""));
    QVERIFY(scene.isValid());
    draw(scene);
    QCOMPARE(panelAt(scene, 0)->topDividerWidth(), 0.0);
    QCOMPARE(panelAt(scene, 0)->bottomDividerWidth(), 0.0);
    panelAt(scene, 1)->setExpanded(false);
    draw(scene);
    scene.step(60);
    const double share = curve(0.3);
    QVERIFY(near(panelAt(scene, 0)->bottomDividerWidth(), 0.5 * share, 0.003));
    QVERIFY(sameColor(panelAt(scene, 0)->bottomDividerColor(),
                      QColor::fromRgbF(float(share), 0, 0, float(share)), 2));
    scene.step(145);
    QCOMPARE(panelAt(scene, 0)->bottomDividerWidth(), 0.5);
    QCOMPARE(panelAt(scene, 1)->topDividerWidth(), 0.5);
    QCOMPARE(panelAt(scene, 1)->bottomDividerWidth(), 0.0);
}

// The source's AnimatedContainer goes to another color too
void tst_ExpansionPanel::otherDividerColor()
{
    SteppedScene scene(page(panel() + panel(), "dividerColor: \"#ff0000\""));
    QVERIFY(scene.isValid());
    draw(scene);
    listOf(scene)->setDividerColor(QColor("#0000ff"));
    draw(scene);
    scene.step(60);
    const float share = float(curve(0.3));
    QVERIFY(sameColor(panelAt(scene, 1)->topDividerColor(),
                      QColor::fromRgbF(1 - share, 0, share), 2));
    scene.step(145);
    QCOMPARE(panelAt(scene, 1)->topDividerColor(), QColor("#0000ff"));
    QCOMPARE(runningClocks(), 0);
}

// flutter: rendering/animated_size.dart, _layoutStable(): an open panel goes to the new height
void tst_ExpansionPanel::bodyOfAnotherHeight()
{
    SteppedScene scene(page(panel("expanded: true")));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *panel = panelAt(scene, 0);
    panel->body()->setImplicitHeight(200);
    draw(scene);
    QCOMPARE(part(panel, "bodyItem")->height(), 100.0);
    scene.step(60);
    QVERIFY(near(part(panel, "bodyItem")->height(), 100 + 100 * curve(0.3), 0.4));
    scene.step(145);
    QCOMPARE(part(panel, "bodyItem")->height(), 200.0);
    QCOMPARE(runningClocks(), 0);
    // two changes before a frame are one
    panel->body()->setImplicitHeight(150);
    panel->body()->setImplicitHeight(100);
    draw(scene);
    QCOMPARE(part(panel, "bodyItem")->height(), 200.0);
    scene.step(100);
    QVERIFY(near(part(panel, "bodyItem")->height(), 200 - 100 * curve(0.5), 0.4));
    scene.step(105);
    // nobody sees that of a closed one
    panel->setExpanded(false);
    draw(scene);
    nextFrame(scene);
    scene.step(195);
    panel->body()->setImplicitHeight(70);
    draw(scene);
    QCOMPARE(runningClocks(), 0);
}

// _layoutChanged(), _layoutUnstable(): from the second frame in which it changes the height is
// followed
void tst_ExpansionPanel::bodyThatGrows()
{
    SteppedScene scene(page(panel("expanded: true")));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *panel = panelAt(scene, 0);
    panel->body()->setImplicitHeight(110);
    draw(scene);
    QCOMPARE(part(panel, "bodyItem")->height(), 100.0);
    for (int height = 120; height <= 160; height += 10) {
        // before the clock ticks, as an animation of the body would set it with the same tick
        steppedAnimationDriver()->advanceBy(16);
        panel->body()->setImplicitHeight(height);
        draw(scene);
        if (height > 120)
            QCOMPARE(part(panel, "bodyItem")->height(), double(height));
    }
    scene.step(16);
    scene.step(16);
    QCOMPARE(part(panel, "bodyItem")->height(), 160.0);
}

void tst_ExpansionPanel::headerPadding()
{
    SteppedScene scene(page(panel("expanded: true") + panel(),
                            "expandedHeaderTopPadding: 40; expandedHeaderBottomPadding: 30\n"
                            "expandedHeaderLeftPadding: 5; expandedHeaderRightPadding: 7"));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *panel = panelAt(scene, 0);
    QCOMPARE(part(panel, "headerItem")->height(), 118.0);
    QCOMPARE(panel->header()->position(), QPointF(5, 40));
    QCOMPARE(panel->header()->width(), 292.0);
    QCOMPARE(panelAt(scene, 1)->header()->position(), QPointF(0, 0));
    listOf(scene)->setExpandedHeaderTopPadding(0);
    draw(scene);
    scene.step(100);
    QVERIFY(near(panel->header()->y(), 40 * (1 - curve(0.5)), 0.2));
    scene.step(105);
    QCOMPARE(panel->header()->y(), 0.0);
}

void tst_ExpansionPanel::taps_data()
{
    QTest::addColumn<bool>("onHeader");
    QTest::newRow("arrow") << false;
    QTest::newRow("header") << true;
}

void tst_ExpansionPanel::taps()
{
    QFETCH(bool, onHeader);
    const QByteArray header = "ListTile { title: \"Title\"; interactive: false }";
    const QByteArray more = onHeader ? "canTapOnHeader: true" : "";
    SteppedScene scene(page(panel(more, "Item { implicitHeight: 100 }", header)
                            + panel(more, "Item { implicitHeight: 100 }", header)));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *panel = panelAt(scene, 1);
    tap(m_touch, panel->header());
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(panel->isExpanded(), onHeader);
    QCOMPARE(calls(scene), onHeader ? QStringLiteral("1+") : QString());
    draw(scene);
    scene.step(600);
    scene.root()->setProperty("calls", QString());
    const bool before = panel->isExpanded();
    // the arrow, or with canTapOnHeader the header below it
    tap(m_touch, part(panel, "expandIconItem"));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(panel->isExpanded(), !before);
    QCOMPARE(calls(scene), before ? QStringLiteral("1-") : QStringLiteral("1+"));
    QVERIFY(!panelAt(scene, 0)->isExpanded());
    // a write of the app is not told
    panel->setExpanded(before);
    QCOMPARE(calls(scene).size(), 2);
    draw(scene);
    scene.step(600);
}

void tst_ExpansionPanel::theAppsModel()
{
    SteppedScene scene(page(panel("expanded: list.open"),
                            "property bool open: false; expandable: false"));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *panel = panelAt(scene, 0);
    tap(m_touch, part(panel, "expandIconItem"));
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(calls(scene), QStringLiteral("0+"));
    QVERIFY(!panel->isExpanded());
    listOf(scene)->setProperty("open", true);
    QVERIFY(panel->isExpanded());
    tap(m_touch, part(panel, "expandIconItem"));
    QCOMPARE(calls(scene), QStringLiteral("0+0-"));
    QVERIFY(panel->isExpanded());
    draw(scene);
    scene.step(600);
}

// The one that closes is told first, and is still open then (expansion_panel.dart:354-375)
void tst_ExpansionPanel::radio()
{
    SteppedScene scene(page("Repeater { model: 3\n"
                            + panel("required property int index; value: \"v\" + index")
                            + "}",
                            "radio: true; initialOpenPanelValue: \"v1\""));
    QVERIFY(scene.isValid());
    draw(scene);
    QVERIFY(!panelAt(scene, 0)->isExpanded());
    QVERIFY(panelAt(scene, 1)->isExpanded());
    QCOMPARE(runningClocks(), 0);

    panelAt(scene, 2)->press();
    QCOMPARE(calls(scene), QStringLiteral("1-2+"));
    QCOMPARE(scene.root()->property("states").toString(), QStringLiteral("coc cco "));
    draw(scene);
    scene.step(205);
    // the same one again closes it, and is told once
    panelAt(scene, 2)->press();
    QCOMPARE(calls(scene), QStringLiteral("1-2+2-"));
    QVERIFY(!panelAt(scene, 2)->isExpanded());
    panelAt(scene, 0)->press();
    QCOMPARE(calls(scene), QStringLiteral("1-2+2-0+"));
    // the panels' own expanded is not asked
    panelAt(scene, 1)->setExpanded(true);
    QVERIFY(!panelAt(scene, 1)->isExpanded());
    QVERIFY(panelAt(scene, 0)->isExpanded());
    draw(scene);
    scene.step(205);
}

// didUpdateWidget (expansion_panel.dart:320-336)
void tst_ExpansionPanel::radioSwitched()
{
    SteppedScene scene(page(panel("value: 0; expanded: true") + panel("value: 1; expanded: true")
                                    + panel("value: 2"),
                            "initialOpenPanelValue: 2"));
    QVERIFY(scene.isValid());
    draw(scene);
    const auto state = [&scene] {
        QString open;
        for (int i = 0; i < 3; ++i)
            open += panelAt(scene, i)->isExpanded() ? QLatin1Char('o') : QLatin1Char('c');
        return open;
    };
    QCOMPARE(state(), QStringLiteral("ooc"));
    listOf(scene)->setRadio(true);
    QCOMPARE(state(), QStringLiteral("cco"));
    panelAt(scene, 0)->press();
    QCOMPARE(state(), QStringLiteral("occ"));
    listOf(scene)->setRadio(false);
    QCOMPARE(state(), QStringLiteral("occ"));
    panelAt(scene, 1)->press();
    QCOMPARE(state(), QStringLiteral("ooc"));
    listOf(scene)->setRadio(true);
    QCOMPARE(state(), QStringLiteral("cco"));
    draw(scene);
    scene.step(205);
}

void tst_ExpansionPanel::sameValues()
{
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("the value of every ExpansionPanel"));
    SteppedScene scene(page(panel("value: 1") + panel("value: 1"), "radio: true"));
    QVERIFY(scene.isValid());
    draw(scene);
}

void tst_ExpansionPanel::unknownElevation()
{
    SteppedScene scene(page(panel(), "elevation: 24"));
    QVERIFY(scene.isValid());
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("the elevation of an ExpansionPanelL"));
    listOf(scene)->setElevation(5);
}

// The state belongs to the place, as with the source's keys (expansion_panel.dart:462): the panel
// after the one that went stands there open and closes
void tst_ExpansionPanel::removedInTheMiddle()
{
    SteppedScene scene(page("Repeater { model: ListModel { id: rows; objectName: \"rows\"\n"
                            "ListElement { open: false }\n"
                            "ListElement { open: true }\n"
                            "ListElement { open: false } }\n"
                            + panel("required property bool open; expanded: open") + "}",
                            "expandable: false\nfunction remove() { rows.remove(1) }"));
    QVERIFY(scene.isValid());
    draw(scene);
    QCOMPARE(listOf(scene)->height(), 48.0 + 16 + 180 + 16 + 48);
    QMetaObject::invokeMethod(listOf(scene), "remove");
    draw(scene);
    auto *panel = panelAt(scene, 1);
    QVERIFY(!panel->isExpanded());
    QCOMPARE(panel->y(), 64.0);
    QCOMPARE(part(panel, "bodyItem")->height(), 100.0);
    scene.step(60);
    QVERIFY(near(part(panel, "bodyItem")->height(), 100 * (1 - curve(0.3)), 0.4));
    QVERIFY(near(panel->topRadius(), 2 * curve(0.7)));
    // the last one has its corners at once
    QCOMPARE(panel->bottomRadius(), 2.0);
    scene.step(145);
    QCOMPARE(listOf(scene)->height(), 97.0);
    QCOMPARE(runningClocks(), 0);
}

void tst_ExpansionPanel::addedAtTheEnd()
{
    SteppedScene scene(page("Repeater { model: list.rows\n" + panel("expanded: true") + "}",
                            "property int rows: 1"));
    QVERIFY(scene.isValid());
    draw(scene);
    listOf(scene)->setProperty("rows", 2);
    draw(scene);
    // the panel is there at once, the gap grows
    QCOMPARE(panelAt(scene, 1)->height(), 180.0);
    QCOMPARE(panelAt(scene, 1)->y(), 180.0);
    scene.step(100);
    QVERIFY(near(panelAt(scene, 1)->y(), 180 + 16 * curve(0.5), 0.1));
    scene.step(105);
    QCOMPARE(panelAt(scene, 1)->y(), 196.0);
    QCOMPARE(runningClocks(), 0);
}

void tst_ExpansionPanel::hiddenPanel()
{
    SteppedScene scene(page(panel() + panel("visible: false") + panel()));
    QVERIFY(scene.isValid());
    draw(scene);
    QCOMPARE(listOf(scene)->height(), 97.0);
    QCOMPARE(panelAt(scene, 2)->y(), 48.5);
    panelAt(scene, 2)->press();
    QCOMPARE(calls(scene), QStringLiteral("2+"));
    draw(scene);
    scene.step(205);
}

void tst_ExpansionPanel::removedByItsHandler()
{
    SteppedScene scene(page("Loader { id: loader; sourceComponent: ExpansionPanelList {\n"
                            "objectName: \"inner\"; width: 100\n"
                            "radio: true; initialOpenPanelValue: 1\n"
                            "onToggled: loader.active = false\n"
                            + panel("value: 1") + panel("value: 2") + "} }"));
    QVERIFY(scene.isValid());
    draw(scene);
    QPointer<ExpansionPanelsLayout> inner;
    const auto all = scene.root()->findChildren<ExpansionPanelsLayout *>();
    for (ExpansionPanelsLayout *list : all) {
        if (list->objectName() == QStringLiteral("inner"))
            inner = list;
    }
    if (!inner) {
        const auto *loader = listOf(scene)->childItems().constFirst();
        inner = loader->property("item").value<ExpansionPanelsLayout *>();
    }
    QVERIFY(inner);
    for (QQuickItem *child : inner->childItems()) {
        auto *panel = qobject_cast<ExpansionPanelFrame *>(child);
        if (panel && !panel->isExpanded()) {
            panel->press();
            break;
        }
    }
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!inner);
}

// A list that is deleted later has a moment without a valid context, in which its clock may still
// tick: it makes no shadow for a new piece then
void tst_ExpansionPanel::goesOnTheWay()
{
    SteppedScene scene(page("Loader { id: loader; objectName: \"loader\"; width: 100\n"
                            "sourceComponent: ExpansionPanelList {\n"
                            + panel() + panel() + "} }"));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *loader = listOf(scene)->childItems().constFirst();
    QCOMPARE(loader->objectName(), QStringLiteral("loader"));
    const QPointer<ExpansionPanelsLayout> inner =
            loader->property("item").value<ExpansionPanelsLayout *>();
    QVERIFY(inner);
    QTest::failOnWarning();
    const auto children = inner->childItems();
    for (QQuickItem *child : children) {
        if (auto *panel = qobject_cast<ExpansionPanelFrame *>(child))
            panel->setExpanded(true);
    }
    loader->setProperty("active", false);
    if (inner)
        inner->ensurePolished();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!inner);
}

// The body stays while the panel is closed, with what was typed into it, and is not seen
void tst_ExpansionPanel::bodyStays()
{
    SteppedScene scene(page(panel({}, "TextInput { text: \"before\"; height: 40 }")));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *panel = panelAt(scene, 0);
    const QPointer<QQuickItem> body = panel->body();
    QVERIFY(body);
    QVERIFY(!body->isVisible());
    body->setProperty("text", QStringLiteral("after"));
    for (const bool open : { true, false, true }) {
        panel->setExpanded(open);
        draw(scene);
        QVERIFY(body->isVisible());
        scene.step(205);
        QCOMPARE(body->isVisible(), open);
    }
    QVERIFY(body);
    QCOMPARE(body->property("text").toString(), QStringLiteral("after"));
    QCOMPARE(body->width(), 360.0);
}

// IgnorePointer around the child that fades out (flutter: widgets/animated_cross_fade.dart)
void tst_ExpansionPanel::bodyTakesNothingWhileItGoes()
{
    SteppedScene scene(page(panel("expanded: true",
                                  "MouseArea { implicitHeight: 100; hoverEnabled: true\n"
                                  "onEntered: ++page.others; onPressed: ++page.others\n"
                                  "onWheel: ++page.others\n"
                                  "Item { anchors.fill: parent\n"
                                  "TapHandler { onTapped: ++page.taps }\n"
                                  "HoverHandler { onHoveredChanged: ++page.others } } }")));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *panel = panelAt(scene, 0);
    const auto taps = [&scene] { return scene.root()->property("taps").toInt(); };
    const QPoint at(20, 85);
    const auto tapAt = [&] {
        QQuickWindow *window = scene.root()->window();
        QTest::touchEvent(window, m_touch).press(0, at, window);
        QTest::touchEvent(window, m_touch).release(0, at, window);
        QTest::qWait(5);
    };
    tapAt();
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(taps(), 1);
    panel->setExpanded(false);
    draw(scene);
    scene.step(20);
    QVERIFY(part(panel, "bodyItem")->mapRectToScene(part(panel, "bodyItem")->boundingRect())
                    .contains(at));
    const auto others = [&scene] { return scene.root()->property("others").toInt(); };
    const int before = others();
    tapAt();
    QQuickWindow *window = scene.root()->window();
    const auto mouse = [&] {
        QTest::mouseMove(window, QPoint(100, 500));
        QTest::mouseMove(window, at);
        QTest::mouseClick(window, Qt::LeftButton, {}, at);
        QTest::wheelEvent(window, at, QPoint(0, 120));
        QTest::mouseMove(window, QPoint(100, 500));
        QTest::qWait(5);
    };
    mouse();
    QCOMPARE(taps(), 1);
    QCOMPARE(others(), before);
    panel->setExpanded(true);
    draw(scene);
    scene.step(20);
    tapAt();
    QCOMPARE(taps(), 2);
    mouse();
    QVERIFY(others() > before);
    scene.step(205);
}

// A positioner knows its height only when it is seen: the way goes there from the first frame on
void tst_ExpansionPanel::positionerInABody()
{
    SteppedScene scene(page(panel({}, "Column { Repeater { model: 3\n"
                                      "Item { width: 10; height: 20 } } }")));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *panel = panelAt(scene, 0);
    panel->setExpanded(true);
    draw(scene);
    QCOMPARE(part(panel, "bodyItem")->height(), 0.0);
    scene.step(100);
    QVERIFY(near(part(panel, "bodyItem")->height(), 60 * curve(0.5), 0.3));
    scene.step(105);
    QCOMPARE(part(panel, "bodyItem")->height(), 60.0);
}

void tst_ExpansionPanel::focusGoesToTheArrow()
{
    SteppedScene scene(page(panel("expanded: true", "TextInput { height: 40 }")));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *panel = panelAt(scene, 0);
    panel->body()->forceActiveFocus();
    QVERIFY(panel->body()->hasActiveFocus());
    panel->setExpanded(false);
    QVERIFY(part(panel, "expandIconItem")->hasActiveFocus());
    draw(scene);
    scene.step(205);
    QVERIFY(part(panel, "expandIconItem")->hasActiveFocus());
}

// Two panels, the first of them open with buttons in its body
static QByteArray buttons()
{
    return page(panel("expanded: true",
                      "Column { Repeater { model: list.more\n"
                      "TextButton { text: \"In the body\" } } }")
                        + panel(),
                "property int more: 2");
}

#define ACTIVATE(scene)                                                                       \
    do {                                                                                      \
        (scene).root()->window()->requestActivate();                                          \
        if (!QTest::qWaitForWindowActive((scene).root()->window()))                           \
            QSKIP("The window is not active.");                                               \
    } while (false)

// ExcludeFocus around the child that fades out (flutter: widgets/animated_cross_fade.dart): the
// Tab key goes past it in both directions, also past what comes into it on the way
void tst_ExpansionPanel::noStopInABodyThatGoes()
{
    SteppedScene scene(buttons());
    QVERIFY(scene.isValid());
    draw(scene);
    ACTIVATE(scene);
    QQuickWindow *window = scene.root()->window();
    auto *panel = panelAt(scene, 0);
    QQuickItem *arrow = part(panel, "expandIconItem");
    QQuickItem *next = part(panelAt(scene, 1), "expandIconItem");
    const auto inBody = [&] { return panel->body()->isAncestorOf(window->activeFocusItem()); };
    arrow->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(inBody());
    arrow->forceActiveFocus(Qt::TabFocusReason);

    const auto passes = [&] {
        QTest::keyClick(window, Qt::Key_Tab);
        QCOMPARE(window->activeFocusItem(), next);
        QVERIFY(next->property("visualFocus").toBool());
        QTest::keyClick(window, Qt::Key_Backtab);
        QCOMPARE(window->activeFocusItem(), arrow);
    };
    panel->setExpanded(false);
    passes();
    if (QTest::currentTestFailed())
        return;
    draw(scene);
    nextFrame(scene);
    QVERIFY(panel->body()->isVisible());
    listOf(scene)->setProperty("more", 4);
    passes();
    if (QTest::currentTestFailed())
        return;

    // turned around, and closed and opened again
    panel->setExpanded(true);
    QTest::keyClick(window, Qt::Key_Tab);
    QVERIFY(inBody());
    for (const bool open : { false, true }) {
        panel->setExpanded(open);
        draw(scene);
        nextFrame(scene);
        scene.step(195);
        arrow->forceActiveFocus(Qt::TabFocusReason);
        QTest::keyClick(window, Qt::Key_Tab);
        QCOMPARE(inBody(), open);
    }
    scene.step(600);
}

// The focus that the app gives to an item in it goes to the arrow
void tst_ExpansionPanel::noFocusForABodyThatGoes()
{
    SteppedScene scene(buttons());
    QVERIFY(scene.isValid());
    draw(scene);
    ACTIVATE(scene);
    QQuickWindow *window = scene.root()->window();
    auto *panel = panelAt(scene, 0);
    QQuickItem *button = panel->body()->childItems().constFirst();
    panel->setExpanded(false);
    draw(scene);
    nextFrame(scene);
    button->forceActiveFocus();
    QCOMPARE(window->activeFocusItem(), part(panel, "expandIconItem"));
    panel->setExpanded(true);
    button->forceActiveFocus();
    QCOMPARE(window->activeFocusItem(), button);
    draw(scene);
    scene.step(600);
}

// What the app has set on the items of a body is as it was, also when the app sets it on the way
// and when the panel goes before the body is closed
void tst_ExpansionPanel::bodyIsLeftAsItWas()
{
    SteppedScene scene(page("Repeater { model: list.rows; "
                                    + panel("expanded: list.open", "list.keptBody") + "}",
                            "property int rows: 1; property bool open: true\n"
                            "property Item keptBody: Item { implicitHeight: 100\n"
                            "Item { objectName: \"a\"; activeFocusOnTab: true }\n"
                            "Item { objectName: \"b\"; activeFocusOnTab: true } }"));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *body = listOf(scene)->property("keptBody").value<QQuickItem *>();
    QVERIFY(body);
    QCOMPARE(panelAt(scene, 0)->body(), body);
    auto *a = body->childItems().at(0);
    auto *b = body->childItems().at(1);
    listOf(scene)->setProperty("open", false);
    draw(scene);
    nextFrame(scene);
    QVERIFY(a->containmentMask());
    b->setActiveFocusOnTab(false);
    b->setContainmentMask(body);
    listOf(scene)->setProperty("rows", 0);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!panelAt(scene, 0));
    QVERIFY(a->activeFocusOnTab());
    QVERIFY(!a->containmentMask());
    QVERIFY(!body->containmentMask());
    QVERIFY(!b->activeFocusOnTab());
    QCOMPARE(b->containmentMask(), body);
    b->setContainmentMask(nullptr);
    // the keys go on without it
    QTest::keyClick(scene.root()->window(), Qt::Key_Tab);
    scene.step(600);
    QCOMPARE(runningClocks(), 0);
}

void tst_ExpansionPanel::keys_data()
{
    QTest::addColumn<bool>("onHeader");
    QTest::newRow("arrow") << false;
    QTest::newRow("header") << true;
}

// The stops of the Tab key and the keys that turn a panel; with canTapOnHeader the header is one
// more, before the arrow; what is in a closed body is none
void tst_ExpansionPanel::keys()
{
    QFETCH(bool, onHeader);
    const QByteArray more = onHeader ? "canTapOnHeader: true" : "";
    const QByteArray body = "TextButton { text: \"In the body\" }";
    SteppedScene scene(page(panel(more, body) + panel(more, body)));
    QVERIFY(scene.isValid());
    draw(scene);
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    if (!QTest::qWaitForWindowActive(window))
        QSKIP("The window is not active.");
    const auto focused = [&]() -> QPair<int, QQuickItem *> {
        for (int i = 0; i < 2; ++i) {
            if (panelAt(scene, i)->isAncestorOf(window->activeFocusItem()))
                return { i, window->activeFocusItem() };
        }
        return { -1, nullptr };
    };
    for (int i = 0; i < 2; ++i) {
        if (onHeader) {
            QTest::keyClick(window, Qt::Key_Tab);
            QCOMPARE(focused().first, i);
            QVERIFY(focused().second != part(panelAt(scene, i), "expandIconItem"));
            QTest::keyClick(window, Qt::Key_Return);
            QVERIFY(panelAt(scene, i)->isExpanded());
            QTest::keyClick(window, Qt::Key_Space);
            QVERIFY(!panelAt(scene, i)->isExpanded());
        }
        QTest::keyClick(window, Qt::Key_Tab);
        QCOMPARE(focused().second, part(panelAt(scene, i), "expandIconItem"));
        bool expanded = false;
        for (const Qt::Key key : { Qt::Key_Space, Qt::Key_Return, Qt::Key_Enter, Qt::Key_Space }) {
            QTest::keyClick(window, key);
            expanded = !expanded;
            QCOMPARE(panelAt(scene, i)->isExpanded(), expanded);
        }
    }
    draw(scene);
    scene.step(600);
}

void tst_ExpansionPanel::pressColors_data()
{
    QTest::addColumn<bool>("onHeader");
    QTest::addColumn<bool>("own");
    QTest::newRow("arrow") << false << false;
    QTest::newRow("arrow, own colors") << false << true;
    QTest::newRow("header") << true << false;
    QTest::newRow("header, own colors") << true << true;
}

// The arrow: its color at 0.1, or the highlightColor as it is (icon_button.dart:745); the header:
// the theme's two colors, or those of the panel (ink_well.dart:1073-1078, 1132-1135)
void tst_ExpansionPanel::pressColors()
{
    QFETCH(bool, onHeader);
    QFETCH(bool, own);
    QByteArray more = onHeader ? "canTapOnHeader: true\n" : "";
    if (own)
        more += "splashColor: \"#8000ff00\"; highlightColor: \"#40ff0000\"";
    SteppedScene scene(page(panel(more)));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *panel = panelAt(scene, 0);
    QQuickWindow *window = scene.root()->window();
    const auto *arrow = part(panel, "expandIconItem");
    const QPoint at = onHeader ? QPoint(100, 24) : QPoint(328, 24);
    QTest::touchEvent(window, m_touch).press(0, at, window);
    QTest::qWait(5);
    SKIP_IF_ACTIVATION_LOST(scene);
    draw(scene);
    if (onHeader) {
        QVERIFY(!arrow->property("down").toBool());
        const QQuickItem *ink = nullptr;
        const auto items = panel->findChildren<QQuickItem *>();
        for (const QQuickItem *item : items) {
            if (item->property("splashColor").isValid() && item != panel)
                ink = item;
        }
        if (!ink) {
            const auto *header = window->mouseGrabberItem();
            header = header ? header : part(panel, "headerItem")->childItems().constFirst();
            QList<const QQuickItem *> left { part(panel, "headerItem") };
            while (!left.isEmpty() && !ink) {
                const QQuickItem *item = left.takeFirst();
                if (item->property("splashColor").isValid())
                    ink = item;
                for (const QQuickItem *child : item->childItems())
                    left.append(child);
            }
        }
        QVERIFY(ink);
        QCOMPARE(ink->property("highlightColor").value<QColor>(),
                 own ? QColor("#40ff0000") : QColor("#66bcbcbc"));
        QCOMPARE(ink->property("splashColor").value<QColor>(),
                 own ? QColor("#8000ff00") : QColor("#66c8c8c8"));
        QVERIFY(ink->property("pressed").toBool());
    } else {
        QVERIFY(arrow->property("down").toBool());
        const auto *container = part(arrow, "background");
        QCOMPARE(container->property("pressedOverlayColor").value<QColor>(),
                 own ? QColor("#ff0000") : QColor(Qt::black));
        QVERIFY(near(container->property("pressedOpacity").toDouble(), own ? 64 / 255.0 : 0.1,
                     1e-4));
    }
    QTest::touchEvent(window, m_touch).release(0, at, window);
    draw(scene);
    scene.step(1000);
    scene.step(1000);
}

// With canTapOnHeader the pointer does not find the arrow: the header is hovered there
void tst_ExpansionPanel::hoverOfTheArrow()
{
    SteppedScene scene(page(panel("canTapOnHeader: true") + panel()));
    QVERIFY(scene.isValid());
    draw(scene);
    QQuickWindow *window = scene.root()->window();
    QTest::mouseMove(window, QPoint(100, 500));
    QTest::mouseMove(window, QPoint(328, 24));
    QTest::qWait(5);
    const auto hovered = [&](int index) {
        return part(part(panelAt(scene, index), "expandIconItem"), "background")
                ->property("hovered")
                .toBool();
    };
    QVERIFY(!hovered(0));
    QTest::mouseMove(window, QPoint(328, 72));
    QTest::qWait(5);
    QVERIFY(hovered(1));
    QTest::mouseMove(window, QPoint(100, 500));
    draw(scene);
    scene.step(600);
}

void tst_ExpansionPanel::mirrored()
{
    SteppedScene scene(page(panel("expanded: true"),
                            "expandedHeaderLeftPadding: 5; expandedHeaderRightPadding: 7"));
    QVERIFY(scene.isValid());
    draw(scene);
    scene.root()->setProperty("rtl", true);
    draw(scene);
    const auto *panel = panelAt(scene, 0);
    // EdgeInsetsDirectional.only(end: 8) (expansion_panel.dart:410); the margin is not directional
    QCOMPARE(part(panel, "expandIconItem")->x(), 8.0);
    QCOMPARE(panel->header()->x(), 61.0);
    QCOMPARE(panel->header()->width(), 292.0);
}

void tst_ExpansionPanel::openWhenMade()
{
    SteppedScene scene(page("Repeater { model: ListModel { ListElement { open: true }\n"
                            "ListElement { open: false } }\n"
                            + panel("required property bool open; expanded: open") + "}"));
    QVERIFY(scene.isValid());
    QCOMPARE(runningClocks(), 0);
    QCOMPARE(listOf(scene)->height(), 180.0 + 16 + 48);
    QCOMPARE(panelAt(scene, 0)->bodyOpacity(), 1.0);
    draw(scene);
    QCOMPARE(runningClocks(), 0);
    QCOMPARE(calls(scene), QString());
}

void tst_ExpansionPanel::notSeen_data()
{
    QTest::addColumn<QByteArray>("place");
    QTest::newRow("hidden") << QByteArray("visible: false");
    QTest::newRow("outside of the window") << QByteArray("y: 700");
}

void tst_ExpansionPanel::notSeen()
{
    QFETCH(QByteArray, place);
    SteppedScene scene(page(panel() + panel(), place));
    QVERIFY(scene.isValid());
    draw(scene);
    panelAt(scene, 0)->setExpanded(true);
    draw(scene);
    QCOMPARE(runningClocks(), 0);
    QCOMPARE(listOf(scene)->implicitHeight(), 180.0 + 16 + 48);
}

void tst_ExpansionPanel::hiddenOnTheWay()
{
    SteppedScene scene(page(panel() + panel()));
    QVERIFY(scene.isValid());
    draw(scene);
    panelAt(scene, 0)->setExpanded(true);
    draw(scene);
    scene.step(50);
    QCOMPARE(runningClocks(), 1);
    listOf(scene)->setVisible(false);
    QCOMPARE(listOf(scene)->implicitHeight(), 180.0 + 16 + 48);
    scene.step(5);
    QCOMPARE(runningClocks(), 0);
}

// The list is the same with Material 3 Expressive, and the arrow keeps its size
void tst_ExpansionPanel::expressive()
{
    SteppedScene scene(page(panel("expanded: true") + panel(),
                            "Theme.styleVariant: Theme.Material3Expressive"));
    QVERIFY(scene.isValid());
    draw(scene);
    QCOMPARE(listOf(scene)->height(), 180.0 + 16 + 48);
    QCOMPARE(part(panelAt(scene, 0), "expandIconItem")->size(), QSizeF(48, 48));
    QCOMPARE(part(part(panelAt(scene, 0), "expandIconItem"), "iconItem")->size(), QSizeF(24, 24));
    panelAt(scene, 1)->setExpanded(true);
    draw(scene);
    scene.step(100);
    QVERIFY(near(part(panelAt(scene, 1), "bodyItem")->height(), 100 * curve(0.5), 0.4));
    scene.step(105);
}

// A window that draws nothing for a moment ends no motion
void tst_ExpansionPanel::exposureLostOnTheWay()
{
    SteppedScene scene(page(panel() + panel()));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *panel = panelAt(scene, 0);
    panel->setExpanded(true);
    draw(scene);
    scene.step(50);
    QQuickWindow *window = scene.root()->window();
    window->hide();
    QTRY_VERIFY(!window->isExposed());
    scene.step(1);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    draw(scene);
    QVERIFY(near(part(panel, "bodyItem")->height(), 100 * curve(0.255), 0.4));
    QVERIFY(near(part(panel, "headerItem")->height(), 48 + 32 * curve(0.255), 0.15));
    QCOMPARE(runningClocks(), 1);
    scene.step(150);
    QCOMPARE(listOf(scene)->height(), 180.0 + 16 + 48);
    QCOMPARE(runningClocks(), 0);
}

void tst_ExpansionPanel::changedWhileCovered()
{
    SteppedScene scene(page(panel() + panel()));
    QVERIFY(scene.isValid());
    draw(scene);
    QQuickWindow *window = scene.root()->window();
    window->hide();
    QTRY_VERIFY(!window->isExposed());
    panelAt(scene, 0)->setExpanded(true);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    draw(scene);
    QCOMPARE(runningClocks(), 0);
    QCOMPARE(listOf(scene)->height(), 180.0 + 16 + 48);
}

// What changes in the step in which the list is shown again was not seen before
void tst_ExpansionPanel::shownTogether()
{
    SteppedScene scene(page(panel() + panel()));
    QVERIFY(scene.isValid());
    draw(scene);
    bool open = false;
    for (const bool shownFirst : { true, false }) {
        listOf(scene)->setVisible(false);
        draw(scene);
        open = !open;
        if (shownFirst)
            listOf(scene)->setVisible(true);
        panelAt(scene, 0)->setExpanded(open);
        if (!shownFirst)
            listOf(scene)->setVisible(true);
        draw(scene);
        QCOMPARE(runningClocks(), 0);
        QCOMPARE(listOf(scene)->height(), open ? 180.0 + 16 + 48 : 97.0);
    }
    // and one that comes later is seen
    panelAt(scene, 0)->setExpanded(true);
    draw(scene);
    QCOMPARE(runningClocks(), 1);
    scene.step(205);
}

static QByteArray nested()
{
    return page(panel("expanded: true",
                      "ExpansionPanelList { objectName: \"inner\"\n"
                              + panel("expanded: true",
                                      "Item { implicitHeight: 100; Item { objectName: \"leaf\"\n"
                                      "anchors.fill: parent\n"
                                      "TapHandler { onTapped: ++page.taps } } }")
                              + "}")
                + panel());
}

static ExpansionPanelFrame *innerPanel(const SteppedScene &scene)
{
    const auto children = panelAt(scene, 0)->body()->childItems();
    for (QQuickItem *child : children) {
        if (auto *panel = qobject_cast<ExpansionPanelFrame *>(child))
            return panel;
    }
    return nullptr;
}

// The outer list follows the inner one
void tst_ExpansionPanel::nestedLists()
{
    SteppedScene scene(nested());
    QVERIFY(scene.isValid());
    draw(scene);
    QVERIFY(innerPanel(scene));
    QCOMPARE(listOf(scene)->height(), 80.0 + 180 + 16 + 48);
    for (const bool open : { false, true }) {
        innerPanel(scene)->setExpanded(open);
        draw(scene);
        for (int i = 0; i < 30; ++i) {
            scene.step(16);
            draw(scene);
        }
        QCOMPARE(runningClocks(), 0);
        QCOMPARE(listOf(scene)->height(), 80.0 + (open ? 180 : 48) + 16 + 48);
    }
}

// The body of the inner list and the one around it fade out at the same time: what is in both
// takes the pointer again when both are open
void tst_ExpansionPanel::listInAListCloses()
{
    for (const bool innerFirst : { true, false }) {
        SteppedScene scene(nested());
        QVERIFY(scene.isValid());
        draw(scene);
        auto *leaf = scene.find("leaf");
        QVERIFY(leaf);
        QVERIFY(!leaf->containmentMask());
        ExpansionPanelFrame *first = innerFirst ? innerPanel(scene) : panelAt(scene, 0);
        ExpansionPanelFrame *second = innerFirst ? panelAt(scene, 0) : innerPanel(scene);
        first->setExpanded(false);
        draw(scene);
        scene.step(50);
        second->setExpanded(false);
        draw(scene);
        scene.step(50);
        QVERIFY(leaf->containmentMask());
        for (int i = 0; i < 40; ++i) {
            scene.step(16);
            draw(scene);
        }
        QVERIFY(!leaf->containmentMask());
        panelAt(scene, 0)->setExpanded(true);
        innerPanel(scene)->setExpanded(true);
        for (int i = 0; i < 40; ++i) {
            draw(scene);
            scene.step(16);
        }
        tap(m_touch, leaf);
        SKIP_IF_ACTIVATION_LOST(scene);
        QCOMPARE(scene.root()->property("taps").toInt(), 1);
    }
}

// The list of an open row becomes that of a closed one and the other way round: no picture has it
// on the way
void tst_ExpansionPanel::reusedRow()
{
    SteppedScene scene("Rectangle { id: page; width: 360; height: 600\n"
                       "Theme.platform: Theme.IOS\n"
                       "ListModel { id: groups; Component.onCompleted: {\n"
                       "for (let i = 0; i < 30; ++i) append({ open: i === 1 || i === 12 }) } }\n"
                       "ListView { objectName: \"view\"; anchors.fill: parent; clip: true\n"
                       "model: groups; cacheBuffer: 0; currentIndex: -1; reuseItems: true\n"
                       "delegate: ExpansionPanelList { id: row; required property int index\n"
                       "required property bool open; width: 360; expandable: false\n"
                       + panel("expanded: row.open") + "} } }");
    QVERIFY(scene.isValid());
    draw(scene);
    auto *view = scene.find("view");
    int open = 0;
    for (const int step : { 60, -60 }) {
        for (int i = 0; i < 20; ++i) {
            view->setProperty("contentY", view->property("contentY").toReal() + step);
            scene.grab();
            const auto rows = view->property("contentItem").value<QQuickItem *>()->childItems();
            for (const QQuickItem *row : rows) {
                if (!row->isVisible() || !qobject_cast<const ExpansionPanelsLayout *>(row))
                    continue;
                const int index = row->property("index").toInt();
                const bool isOpen = index == 1 || index == 12;
                QCOMPARE(row->height(), isOpen ? 180.0 : 48.0);
                open += isOpen;
            }
            scene.step(16);
            QCOMPARE(runningClocks(), 0);
        }
    }
    QVERIFY(open > 10);
}

static QByteArray model(const QByteArray &function)
{
    return "expandable: false\nListModel { id: rows; ListElement { open: false }\n"
           "ListElement { open: true } ListElement { open: false } }\n"
           "function change() { " + function + " }\n";
}

static const char *const rowsOfTheModel = "required property bool open; expanded: open";

// The panels go into the state of their new places
void tst_ExpansionPanel::insertedAndMoved()
{
    struct
    {
        QByteArray change;
        QList<bool> open;
        double height;
    } const cases[] = {
        { "rows.insert(0, { open: false })", { false, false, true, false },
          48 + 1 + 48 + 16 + 180 + 16 + 48 },
        { "rows.insert(1, { open: true })", { false, true, true, false },
          48 + 16 + 180 + 16 + 180 + 16 + 48 },
        { "rows.move(1, 0, 1); forceLayout()", { true, false, false },
          180 + 16 + 48 + 1 + 48 },
    };
    for (const auto &one : cases) {
        SteppedScene scene(page("Repeater { model: rows\n" + panel(rowsOfTheModel) + "}",
                                model(one.change)));
        QVERIFY(scene.isValid());
        draw(scene);
        QCOMPARE(listOf(scene)->height(), 48.0 + 16 + 180 + 16 + 48);
        QVERIFY(QMetaObject::invokeMethod(listOf(scene), "change"));
        draw(scene);
        QCOMPARE(runningClocks(), 1);
        // a place that was closed begins there
        QCOMPARE(bodyRect(scene, 0).height(), 0.0);
        QCOMPARE(bodyRect(scene, 1).height(), 100.0);
        nextFrame(scene);
        scene.step(195);
        for (int i = 0; i < one.open.size(); ++i) {
            QCOMPARE(panelAt(scene, i)->isExpanded(), one.open.at(i));
            QCOMPARE(bodyRect(scene, i).height(), one.open.at(i) ? 100.0 : 0.0);
        }
        QCOMPARE(listOf(scene)->height(), one.height);
        QCOMPARE(runningClocks(), 0);
    }
}

void tst_ExpansionPanel::replacedAndEmptied()
{
    SteppedScene scene(page("Repeater { model: rows\n" + panel(rowsOfTheModel) + "}",
                            model("rows.remove(1); rows.insert(1, { open: true })")
                                    + "function clear() { rows.clear() }\n"
                                      "function add() { rows.append({ open: true }) }"));
    QVERIFY(scene.isValid());
    draw(scene);
    const QPointer<ExpansionPanelFrame> before = panelAt(scene, 1);
    QVERIFY(QMetaObject::invokeMethod(listOf(scene), "change"));
    draw(scene);
    QVERIFY(panelAt(scene, 1) != before);
    QCOMPARE(runningClocks(), 0);
    QCOMPARE(listOf(scene)->height(), 48.0 + 16 + 180 + 16 + 48);

    QVERIFY(QMetaObject::invokeMethod(listOf(scene), "clear"));
    draw(scene);
    QCOMPARE(listOf(scene)->height(), 0.0);
    QCOMPARE(shadows(scene).size(), 0);
    QCOMPARE(runningClocks(), 0);
    QVERIFY(QMetaObject::invokeMethod(listOf(scene), "add"));
    draw(scene);
    QCOMPARE(listOf(scene)->height(), 180.0);
    QCOMPARE(shadows(scene).size(), 1);
    QCOMPARE(runningClocks(), 0);
}

// Values that count the rows are equal for a moment while a row comes at the front
void tst_ExpansionPanel::valuesThatShift()
{
    QTest::failOnWarning(QRegularExpression("the value of every ExpansionPanel"));
    SteppedScene scene(page("Repeater { model: rows\n"
                            + panel("required property int index; value: index") + "}",
                            model("rows.insert(0, { open: false })")
                                    + "radio: true; initialOpenPanelValue: 1"));
    QVERIFY(scene.isValid());
    draw(scene);
    QVERIFY(QMetaObject::invokeMethod(listOf(scene), "change"));
    draw(scene);
    nextFrame(scene);
    scene.step(195);
    for (int i = 0; i < 4; ++i)
        QCOMPARE(panelAt(scene, i)->isExpanded(), i == 1);
}

// An open body whose text has its lines only with the width
void tst_ExpansionPanel::widthThatComes()
{
    SteppedScene scene("Item { width: 360; height: 600\n"
                       "ExpansionPanelList { objectName: \"list\"; width: 0\n"
                       + panel("expanded: true",
                               "Text { wrapMode: Text.Wrap; text: \"word \".repeat(60) }")
                       + "} }");
    QVERIFY(scene.isValid());
    draw(scene);
    scene.step(16);
    listOf(scene)->setWidth(200);
    draw(scene);
    const auto *panel = panelAt(scene, 0);
    QVERIFY(panel->body()->height() > 60);
    QCOMPARE(part(panel, "bodyItem")->height(), panel->body()->height());
    QCOMPARE(runningClocks(), 0);
}

// The body is faded as one picture, unless a texture may be too small for it
void tst_ExpansionPanel::bodyAsOnePicture()
{
    SteppedScene scene(page(panel("expanded: true")));
    QVERIFY(scene.isValid());
    draw(scene);
    auto *panel = panelAt(scene, 0);
    QQuickItem *holder = panel->body()->parentItem();
    const auto isLayer = [holder] {
        return QQmlProperty(holder, QStringLiteral("layer.enabled")).read().toBool();
    };
    QVERIFY(!isLayer());
    panel->setExpanded(false);
    draw(scene);
    scene.step(50);
    QVERIFY(holder->opacity() > 0 && holder->opacity() < 1);
    QVERIFY(isLayer());
    const double limit = 4096 / scene.root()->window()->effectiveDevicePixelRatio();
    holder->setHeight(limit + 1);
    QVERIFY(!isLayer());
    holder->setHeight(limit);
    QVERIFY(isLayer());
    holder->setWidth(limit + 1);
    QVERIFY(!isLayer());
    holder->setWidth(limit);
    QVERIFY(isLayer());
    scene.step(155);
    QVERIFY(!isLayer());
}

// The arrow is as large with the density of a desktop, and stays in the middle of a header that is
// higher with a larger text
void tst_ExpansionPanel::otherPlatformAndTextScale()
{
    SteppedScene scene(page(panel({}, "Item { }",
                                  "ListTile { title: \"Title\"; interactive: false }"),
                            "Theme.platform: Theme.MacOS; property real scaled: 1\n"
                            "Theme.textScale: scaled"));
    QVERIFY(scene.isValid());
    draw(scene);
    const auto *panel = panelAt(scene, 0);
    const auto *arrow = part(panel, "expandIconItem");
    QCOMPARE(arrow->size(), QSizeF(48, 48));
    const double before = panel->header()->height();
    listOf(scene)->setProperty("scaled", 3);
    draw(scene);
    const double height = panel->header()->height();
    QVERIFY(height > before && height > 48);
    QCOMPARE(part(panel, "headerItem")->height(), height);
    QCOMPARE(arrow->y(), (height - 48) / 2);
    QCOMPARE(listOf(scene)->height(), height);
    QCOMPARE(runningClocks(), 0);
}

int main(int argc, char **argv)
{
    return steppedSceneMain<tst_ExpansionPanel>(argc, argv);
}

#include "tst_expansionpanel.moc"
