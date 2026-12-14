// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "snackbar/snackbarmotion.h"

#include <QtQml/QQmlContext>
#include <QtQml/QQmlProperty>
#include <QtGui/QAccessible>
#include <QtGui/QFontDatabase>
#include <QtCore/QDir>
#include <QtCore/QFileInfo>

using Material3::SnackBarMotion;

// The style's SnackBar at moments of its entrance, its display time and its exit, on the
// test's own clock (ink/steppedscene.h): the container, which is the bar's background,
// against what the reference measures of the original (tools/golden/reference/snack_bar/
// text.open-0100.macos.light.json and text.open-0175.macos.light.json,
// tools/golden/SCENES.md "snack_bar"), and against the source's rules where no reference
// captures a moment (snack_bar.dart:29-37, 594-610, 871-896; scaffold.dart:493-501,
// 670-685).
//
// The scenes are the reference's: the bar in an item of 360 x 160 that stands for the
// Scaffold, with the window as large as that item for the fixed bar and 16 higher for
// the floating one. "At a moment a part is the rect inside the scene": what lies below
// the window's bottom edge is cut off before comparing.
//
// The expected numbers of the curves are those of tst_snackbarmotion.cpp, computed
// outside of this project's code by the framework's rule for a Cubic.
class tst_SnackBarAnimation : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void opensInTheWindowOfTheScene();
    void fixedEntrance_data();
    void fixedEntrance();
    void fixedExit_data();
    void fixedExit();
    void fixedClosedWhileEntering();
    void floatingEntrance_data();
    void floatingEntrance();
    void floatingExit_data();
    void floatingExit();
    void floatingClosedWhileEntering();
    void displayTime();
    void displayTimeFollowsDuration();
    void pausedHoldsTheRest();
    void pausedFromTheStart();
    void persistsWithAction();
    void persistIsAskedWhenTheTimeIsUp();
    void closeEndsTheDisplayTime();
    void showsAgain();
    void announcesTheMessage();
    void buttonsForAssistiveTechnology();
    void pressActionsOfTheButtons();
};

// The Roboto of the reference (tools/golden/fonts), found from this file's place
static void loadRoboto()
{
    const QDir fonts(QFileInfo(QStringLiteral(__FILE__)).absoluteDir().filePath(
            QStringLiteral("../../../tools/golden/fonts")));
    for (const char *name : { "Roboto-Regular.ttf", "Roboto-Medium.ttf" }) {
        const QString path = fonts.filePath(QLatin1String(name));
        if (QFontDatabase::addApplicationFont(path) < 0)
            qWarning() << "Could not load" << path;
    }
}

static QByteArray scene(bool floating, const QByteArray &properties = {})
{
    const QByteArray bar = "SnackBar { id: bar; objectName: \"bar\"; content: \"Supporting text\"\n"
                           "Theme.platform: Theme.MacOS; Theme.brightness: Theme.Light\n"
                           "Theme.fontFamily: \"Roboto\"\n"
            + QByteArray(floating ? "behavior: SnackBar.Floating\n" : "") + properties + "}\n";
    return "Item { id: root; width: 360; height: " + QByteArray(floating ? "176" : "160")
            + "\n"
              "function openBar() { bar.open() }\n"
              "function closeBar() { bar.close() }\n"
              "Item { width: 360; height: 160\n"
            + bar + "} }";
}

static QObject *barOf(const SteppedScene &scene)
{
    return scene.find<QObject>(QStringLiteral("bar"));
}

static QQuickItem *part(QObject *bar, const char *name)
{
    return bar->property(name).value<QQuickItem *>();
}

// The rect of an item in the scene, and the part of it that is inside the window
static QRectF sceneRect(const QQuickItem *item)
{
    return item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
}

static QRectF inScene(const QQuickItem *item)
{
    return sceneRect(item).intersected(QRectF(QPointF(0, 0), item->window()->size()));
}

static void call(const SteppedScene &scene, const char *function)
{
    QVERIFY(QMetaObject::invokeMethod(scene.root(), function));
}

// The measure files have three decimals: a value is within half of the last one, and a
// computed value as close as the arithmetic of real numbers allows
static constexpr qreal referenceTolerance = 0.0005;
static constexpr qreal computedTolerance = 1e-6;

#define COMPARE_RECT(actual, left, top, wide, high, tolerance) \
    do { \
        const QRectF box = (actual); \
        const QRectF expected(left, top, wide, high); \
        QVERIFY2(qAbs(box.x() - expected.x()) <= (tolerance) \
                         && qAbs(box.y() - expected.y()) <= (tolerance) \
                         && qAbs(box.width() - expected.width()) <= (tolerance) \
                         && qAbs(box.height() - expected.height()) <= (tolerance), \
                 qPrintable(QStringLiteral("(%1, %2, %3 x %4), expected (%5, %6, %7 x %8)") \
                                    .arg(box.x(), 0, 'f', 4) \
                                    .arg(box.y(), 0, 'f', 4) \
                                    .arg(box.width(), 0, 'f', 4) \
                                    .arg(box.height(), 0, 'f', 4) \
                                    .arg(expected.x(), 0, 'f', 4) \
                                    .arg(expected.y(), 0, 'f', 4) \
                                    .arg(expected.width(), 0, 'f', 4) \
                                    .arg(expected.height(), 0, 'f', 4))); \
    } while (false)

void tst_SnackBarAnimation::initTestCase()
{
    loadRoboto();
    // Qt Quick Controls gives a control its role and its name only while accessibility
    // is in use (tests/auto/buttons/tst_accessible.cpp)
    QAccessible::setActive(true);
}

void tst_SnackBarAnimation::opensInTheWindowOfTheScene()
{
    SteppedScene scene(::scene(false));
    QVERIFY(scene.isValid());
    QObject *bar = barOf(scene);
    QVERIFY(bar);
    QCOMPARE(bar->property("visible").toBool(), false);
    call(scene, "openBar");
    scene.step(0);
    QCOMPARE(bar->property("visible").toBool(), true);
    QCOMPARE(bar->property("opened").toBool(), false);
    // nothing of it is in the scene yet
    QVERIFY(inScene(part(bar, "background")).isEmpty());
    scene.step(SnackBarMotion::transitionDuration);
    QCOMPARE(bar->property("opened").toBool(), true);
    QQuickItem *background = part(bar, "background");
    QCOMPARE(background->window(), scene.root()->window());
    COMPARE_RECT(sceneRect(background), 0, 112, 360, 48, 0.0);
}

void tst_SnackBarAnimation::fixedEntrance_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("top");
    QTest::addColumn<qreal>("tolerance");

    // text.open-0100 and text.open-0175 (.macos.light.json; the same in dark): the
    // container at 130.558 and 114.966. The others: 160 - 48 x fastOutSlowIn.
    QTest::newRow("25") << 25 << 160.0 - 48.0 * 0.025724158 << computedTolerance;
    QTest::newRow("100") << 100 << 130.558 << referenceTolerance;
    QTest::newRow("175") << 175 << 114.966 << referenceTolerance;
    QTest::newRow("225") << 225 << 160.0 - 48.0 * 0.994376162 << computedTolerance;
    QTest::newRow("250") << 250 << 112.0 << 0.0;
}

// The fixed bar rises with its full height of 48 from the scene's bottom edge, and does
// not fade (snack_bar.dart:888-895)
void tst_SnackBarAnimation::fixedEntrance()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, top);
    QFETCH(qreal, tolerance);

    SteppedScene scene(::scene(false));
    QVERIFY(scene.isValid());
    QObject *bar = barOf(scene);
    call(scene, "openBar");
    scene.step(0);
    scene.step(milliseconds);

    QQuickItem *background = part(bar, "background");
    COMPARE_RECT(sceneRect(background), 0, top, 360, 48, tolerance);
    COMPARE_RECT(inScene(background), 0, top, 360, 160 - top, tolerance);
    // the label at its settled distance of 14 from the bar's top: text.open-0100 has
    // [24, 144.558, 312, 15.442] in the scene, text.open-0175 [24, 128.966, 312, 20]
    if (top + 14 < 160)
        COMPARE_RECT(inScene(part(bar, "labelItem")), 24, top + 14, 312,
                     qMin(20.0, 160 - top - 14), tolerance);
    else
        QVERIFY(inScene(part(bar, "labelItem")).isEmpty());
    QCOMPARE(bar->property("opacity").toDouble(), 1.0);
    QCOMPARE(bar->property("opened").toBool(), milliseconds == 250);
}

void tst_SnackBarAnimation::fixedExit_data()
{
    QTest::addColumn<int>("milliseconds"); // since close()
    QTest::addColumn<qreal>("top");

    // The controller runs back in 250 ms (scaffold.dart:493, no reverseDuration:
    // scaffold.dart:367-370) and the bar sinks on the same curve (snack_bar.dart:596,
    // which has no reverse curve): the moment m is the entrance's 250 - m
    QTest::newRow("0") << 0 << 112.0;
    QTest::newRow("125") << 125 << 160.0 - 48.0 * 0.775580481;
    QTest::newRow("150") << 150 << 160.0 - 48.0 * 0.613373891;
    QTest::newRow("225") << 225 << 160.0 - 48.0 * 0.025724158;
}

void tst_SnackBarAnimation::fixedExit()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, top);

    SteppedScene scene(::scene(false));
    QVERIFY(scene.isValid());
    QObject *bar = barOf(scene);
    call(scene, "openBar");
    scene.step(0);
    scene.step(250);
    QVERIFY(bar->property("opened").toBool());
    call(scene, "closeBar");
    scene.step(0);
    scene.step(milliseconds);

    COMPARE_RECT(sceneRect(part(bar, "background")), 0, top, 360, 48, computedTolerance);
    QCOMPARE(bar->property("opacity").toDouble(), 1.0);
    QVERIFY(bar->property("visible").toBool());

    scene.step(250 - milliseconds);
    QCOMPARE(bar->property("visible").toBool(), false);
}

// A bar that is closed while it enters runs back from where it is, in the share of the
// time the way back has of the whole (flutter 3.41.7:
// animation/animation_controller.dart:663-668)
void tst_SnackBarAnimation::fixedClosedWhileEntering()
{
    SteppedScene scene(::scene(false));
    QVERIFY(scene.isValid());
    QObject *bar = barOf(scene);
    call(scene, "openBar");
    scene.step(0);
    scene.step(100);
    call(scene, "closeBar");
    scene.step(0);
    scene.step(50);
    // back at the entrance's 50 ms
    COMPARE_RECT(sceneRect(part(bar, "background")), 0, 160.0 - 48.0 * 0.134864450, 360, 48,
                 computedTolerance);
    QVERIFY(bar->property("visible").toBool());
    scene.step(49);
    QVERIFY(bar->property("visible").toBool());
    scene.step(1);
    QCOMPARE(bar->property("visible").toBool(), false);
}

void tst_SnackBarAnimation::floatingEntrance_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("factor");
    QTest::addColumn<qreal>("opacity");

    // No reference captures the floating bar's entrance. The rule: the box of the bar
    // with its margin, 63 high, is uncovered from below with Curves.easeInOutQuart
    // (snack_bar.dart:33, 607, 881-883), and the bar fades in over
    // Interval(0.4, 0.6, curve: Curves.easeInCirc) (snack_bar.dart:36, 598, 878-879)
    QTest::newRow("50") << 50 << 0.030474031 << 0.0;
    QTest::newRow("100") << 100 << 0.216985106 << 0.0;
    QTest::newRow("125") << 125 << 0.593261719 << 0.118197910;
    QTest::newRow("150") << 150 << 0.839332700 << 1.0;
    QTest::newRow("175") << 175 << 0.930475885 << 1.0;
    QTest::newRow("250") << 250 << 1.0 << 1.0;
}

void tst_SnackBarAnimation::floatingEntrance()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, factor);
    QFETCH(qreal, opacity);

    SteppedScene scene(::scene(true));
    QVERIFY(scene.isValid());
    QObject *bar = barOf(scene);
    call(scene, "openBar");
    scene.step(0);
    scene.step(milliseconds);

    QQuickItem *background = part(bar, "background");
    // the bar stands where it ends up (floating.enabled.macos.light.json: container
    // [15, 102, 330, 48])
    COMPARE_RECT(sceneRect(background), 15, 102, 330, 48, computedTolerance);
    // what is uncovered of the box: the popup, which clips (snack_bar.dart:901), lies on
    // the bottom edge of the item of 160
    const qreal high = 63.0 * factor;
    COMPARE_RECT(sceneRect(background->parentItem()), 0, 160 - high, 360, high,
                 computedTolerance);
    QVERIFY2(qAbs(bar->property("opacity").toDouble() - opacity) <= computedTolerance,
             qPrintable(QString::number(bar->property("opacity").toDouble(), 'f', 9)));
}

void tst_SnackBarAnimation::floatingExit_data()
{
    QTest::addColumn<int>("milliseconds"); // since close()
    QTest::addColumn<qreal>("opacity");

    // The box keeps its height (Threshold(0.0), snack_bar.dart:605-609) and the fade runs
    // back on its curve (snack_bar.dart:598): the moment m is the entrance's 250 - m
    QTest::newRow("0") << 0 << 1.0;
    QTest::newRow("100") << 100 << 1.0;
    QTest::newRow("110") << 110 << 0.356088459;
    QTest::newRow("125") << 125 << 0.118197910;
    QTest::newRow("150") << 150 << 0.0;
    QTest::newRow("249") << 249 << 0.0;
}

void tst_SnackBarAnimation::floatingExit()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, opacity);

    SteppedScene scene(::scene(true));
    QVERIFY(scene.isValid());
    QObject *bar = barOf(scene);
    call(scene, "openBar");
    scene.step(0);
    scene.step(250);
    call(scene, "closeBar");
    scene.step(0);
    scene.step(milliseconds);

    QQuickItem *background = part(bar, "background");
    COMPARE_RECT(sceneRect(background), 15, 102, 330, 48, computedTolerance);
    COMPARE_RECT(sceneRect(background->parentItem()), 0, 97, 360, 63, computedTolerance);
    QVERIFY2(qAbs(bar->property("opacity").toDouble() - opacity) <= computedTolerance,
             qPrintable(QString::number(bar->property("opacity").toDouble(), 'f', 9)));
    QVERIFY(bar->property("visible").toBool());

    scene.step(250 - milliseconds);
    QCOMPARE(bar->property("visible").toBool(), false);
}

// Closed before it has fully entered, the floating bar runs back on the curve it came on
// and shrinks (flutter 3.41.7: animation/animations.dart:396-399, 419-425)
void tst_SnackBarAnimation::floatingClosedWhileEntering()
{
    SteppedScene scene(::scene(true));
    QVERIFY(scene.isValid());
    QObject *bar = barOf(scene);
    call(scene, "openBar");
    scene.step(0);
    scene.step(125);
    call(scene, "closeBar");
    scene.step(0);
    scene.step(25);
    // the entrance's 100 ms
    const qreal high = 63.0 * 0.216985106;
    COMPARE_RECT(sceneRect(part(bar, "background")->parentItem()), 0, 160 - high, 360, high,
                 computedTolerance);
    QCOMPARE(bar->property("opacity").toDouble(), 0.0);
    scene.step(99);
    QVERIFY(bar->property("visible").toBool());
    scene.step(1);
    QCOMPARE(bar->property("visible").toBool(), false);
}

// The bar stays 4000 ms (snack_bar.dart:31), counted from the end of the entrance
// (scaffold.dart:675-677), and then leaves by itself (scaffold.dart:683): the reference's
// settled capture at 3000 ms has it in its place
void tst_SnackBarAnimation::displayTime()
{
    SteppedScene scene(::scene(false));
    QVERIFY(scene.isValid());
    QObject *bar = barOf(scene);
    call(scene, "openBar");
    scene.step(0);
    scene.step(250);
    QVERIFY(bar->property("opened").toBool());
    scene.step(3000);
    QVERIFY(bar->property("opened").toBool());
    COMPARE_RECT(sceneRect(part(bar, "background")), 0, 112, 360, 48, 0.0);
    scene.step(999);
    COMPARE_RECT(sceneRect(part(bar, "background")), 0, 112, 360, 48, 0.0);
    QVERIFY(bar->property("opened").toBool());
    // the time is up: the exit begins
    scene.step(1);
    scene.step(125);
    COMPARE_RECT(sceneRect(part(bar, "background")), 0, 160.0 - 48.0 * 0.775580481, 360, 48,
                 computedTolerance);
    scene.step(125);
    QCOMPARE(bar->property("visible").toBool(), false);
}

void tst_SnackBarAnimation::displayTimeFollowsDuration()
{
    SteppedScene scene(::scene(false, "duration: 1000\n"));
    QVERIFY(scene.isValid());
    QObject *bar = barOf(scene);
    call(scene, "openBar");
    scene.step(0);
    scene.step(250);
    scene.step(999);
    QVERIFY(bar->property("opened").toBool());
    scene.step(1);
    scene.step(250);
    QCOMPARE(bar->property("visible").toBool(), false);
}

// paused holds the clock of duration, and what was left of it runs on afterwards
void tst_SnackBarAnimation::pausedHoldsTheRest()
{
    SteppedScene scene(::scene(false));
    QObject *bar = barOf(scene);
    QVERIFY(bar);
    call(scene, "openBar");
    scene.step(0);
    scene.step(250);
    scene.step(3000);
    bar->setProperty("paused", true);
    scene.step(0);
    scene.step(10000);
    QVERIFY(bar->property("opened").toBool());
    bar->setProperty("paused", false);
    scene.step(0);
    scene.step(999);
    QVERIFY(bar->property("opened").toBool());
    scene.step(1);
    scene.step(250);
    QCOMPARE(bar->property("visible").toBool(), false);
}

// Paused while it enters, which it does as ever: the clock has its whole time left. persist is
// asked at its end.
void tst_SnackBarAnimation::pausedFromTheStart()
{
    SteppedScene scene(::scene(false, "paused: true; persist: true\n"));
    QObject *bar = barOf(scene);
    QVERIFY(bar);
    call(scene, "openBar");
    scene.step(0);
    scene.step(250);
    QVERIFY(bar->property("opened").toBool());
    scene.step(5000);
    bar->setProperty("paused", false);
    scene.step(0);
    scene.step(3999);
    bar->setProperty("persist", false);
    QVERIFY(bar->property("opened").toBool());
    scene.step(1);
    scene.step(250);
    QCOMPARE(bar->property("visible").toBool(), false);
}

// A bar with an action persists unless told otherwise (snack_bar.dart:323)
void tst_SnackBarAnimation::persistsWithAction()
{
    SteppedScene scene(::scene(false, "actionLabel: \"Action\"\n"));
    QVERIFY(scene.isValid());
    QObject *bar = barOf(scene);
    QCOMPARE(bar->property("persist").toBool(), true);
    call(scene, "openBar");
    scene.step(0);
    scene.step(250);
    scene.step(4000);
    scene.step(1000);
    QVERIFY(bar->property("opened").toBool());

    SteppedScene notPersisting(::scene(false, "actionLabel: \"Action\"; persist: false\n"));
    QVERIFY(notPersisting.isValid());
    QObject *other = barOf(notPersisting);
    call(notPersisting, "openBar");
    notPersisting.step(0);
    notPersisting.step(250);
    notPersisting.step(4000);
    notPersisting.step(250);
    QCOMPARE(other->property("visible").toBool(), false);
}

// The source's timer asks persist when it fires (scaffold.dart:680-682); a bar that
// persisted then stays, whatever persist becomes later
void tst_SnackBarAnimation::persistIsAskedWhenTheTimeIsUp()
{
    SteppedScene scene(::scene(false, "persist: true\n"));
    QVERIFY(scene.isValid());
    QObject *bar = barOf(scene);
    call(scene, "openBar");
    scene.step(0);
    scene.step(250);
    scene.step(2000);
    QVERIFY(bar->setProperty("persist", false));
    scene.step(2000);
    scene.step(250);
    QCOMPARE(bar->property("visible").toBool(), false);

    SteppedScene late(::scene(false, "persist: true\n"));
    QVERIFY(late.isValid());
    QObject *lateBar = barOf(late);
    call(late, "openBar");
    late.step(0);
    late.step(250);
    late.step(4100);
    QVERIFY(lateBar->setProperty("persist", false));
    late.step(5000);
    QVERIFY(lateBar->property("opened").toBool());
}

// Closing stops the time (scaffold.dart:500-501): a bar shown again gets its full time
void tst_SnackBarAnimation::closeEndsTheDisplayTime()
{
    SteppedScene scene(::scene(false));
    QVERIFY(scene.isValid());
    QObject *bar = barOf(scene);
    call(scene, "openBar");
    scene.step(0);
    scene.step(250);
    scene.step(3000);
    call(scene, "closeBar");
    scene.step(0);
    scene.step(250);
    QCOMPARE(bar->property("visible").toBool(), false);
    call(scene, "openBar");
    scene.step(0);
    scene.step(250);
    scene.step(3999);
    QVERIFY(bar->property("opened").toBool());
    scene.step(1);
    scene.step(250);
    QCOMPARE(bar->property("visible").toBool(), false);
}

// Shown again, the bar enters from the beginning
void tst_SnackBarAnimation::showsAgain()
{
    SteppedScene scene(::scene(false));
    QVERIFY(scene.isValid());
    QObject *bar = barOf(scene);
    call(scene, "openBar");
    scene.step(0);
    scene.step(250);
    call(scene, "closeBar");
    scene.step(0);
    scene.step(250);
    QCOMPARE(bar->property("visible").toBool(), false);
    call(scene, "openBar");
    scene.step(0);
    scene.step(100);
    COMPARE_RECT(sceneRect(part(bar, "background")), 0, 130.558, 360, 48, referenceTolerance);
}

static QStringList announcements;
static QList<QAccessible::AnnouncementPoliteness> politenesses;

static void recordAnnouncement(QAccessibleEvent *event)
{
    if (event->type() != QAccessible::Announcement)
        return;
    const auto *announcement = static_cast<QAccessibleAnnouncementEvent *>(event);
    announcements.append(announcement->message());
    politenesses.append(announcement->politeness());
}

// In place of the source's live region (snack_bar.dart:849-851): the message is announced
// politely when the bar begins to show, once per showing
void tst_SnackBarAnimation::announcesTheMessage()
{
    QAccessible::setActive(true);
    announcements.clear();
    politenesses.clear();
    QAccessible::installUpdateHandler(recordAnnouncement);
    {
        SteppedScene scene(::scene(false));
        QVERIFY(scene.isValid());
        call(scene, "openBar");
        scene.step(0);
        scene.step(250);
        QCOMPARE(announcements, QStringList { QStringLiteral("Supporting text") });
        QCOMPARE(politenesses.value(0), QAccessible::AnnouncementPoliteness::Polite);
        call(scene, "closeBar");
        scene.step(0);
        scene.step(250);
        QCOMPARE(announcements.size(), 1);
    }
    QAccessible::installUpdateHandler(nullptr);
}

// The buttons in the accessibility tree below the window, depth first
static void collectButtons(QAccessibleInterface *interface, QList<QAccessibleInterface *> &buttons)
{
    if (!interface)
        return;
    if (interface->role() == QAccessible::Button)
        buttons.append(interface);
    for (int i = 0; i < interface->childCount(); ++i)
        collectButtons(interface->child(i), buttons);
}

static QQuickItem *buttonOf(QQuickItem *part)
{
    for (QQuickItem *item = part; item; item = item->parentItem()) {
        if (QAccessible::queryAccessibleInterface(item)
            && QAccessible::queryAccessibleInterface(item)->role() == QAccessible::Button)
            return item;
    }
    return nullptr;
}

static const QByteArray buttonsProperties = "actionLabel: \"Action\"; showCloseIcon: true\n"
                                            "property int pressed: 0\n"
                                            "onActionPressed: ++pressed\n";

// The action and the close icon are not in the window's Tab order (a popup that takes no
// focus, see tst_snackbar.qml), but assistive technology finds them while the bar is open,
// with no focus in it: in the tree below the window, as buttons. The action has its label
// as its name. The close icon has the name an app gives it (its button's text, which an
// icon button does not draw); the library has no strings, so without one it is unnamed.
void tst_SnackBarAnimation::buttonsForAssistiveTechnology()
{
    SteppedScene scene(::scene(false, buttonsProperties));
    QVERIFY(scene.isValid());
    QObject *bar = barOf(scene);
    call(scene, "openBar");
    scene.step(0);
    scene.step(250);
    QVERIFY(bar->property("opened").toBool());

    QQuickItem *action = buttonOf(part(bar, "actionItem"));
    QQuickItem *close = buttonOf(part(bar, "closeIconItem"));
    QVERIFY(action);
    QVERIFY(close);
    QVERIFY(!action->hasActiveFocus());
    QVERIFY(!close->hasActiveFocus());

    QList<QAccessibleInterface *> buttons;
    collectButtons(QAccessible::queryAccessibleInterface(scene.root()->window()), buttons);
    QAccessibleInterface *actionInterface = nullptr;
    QAccessibleInterface *closeInterface = nullptr;
    for (QAccessibleInterface *button : buttons) {
        if (button->object() == action)
            actionInterface = button;
        else if (button->object() == close)
            closeInterface = button;
    }
    QVERIFY2(actionInterface, "the action is in the tree below the window");
    QVERIFY2(closeInterface, "the close icon is in the tree below the window");
    QCOMPARE(actionInterface->text(QAccessible::Name), QStringLiteral("Action"));
    QVERIFY(!actionInterface->state().disabled);
    QVERIFY(!actionInterface->state().invisible);
    QCOMPARE(closeInterface->text(QAccessible::Name), QString());
    // an app names it by its button's text, or by Accessible.name on that button
    QVERIFY(close->setProperty("text", QStringLiteral("Close")));
    QCOMPARE(closeInterface->text(QAccessible::Name), QStringLiteral("Close"));
    QQmlProperty accessibleName(close, QStringLiteral("Accessible.name"), qmlContext(close));
    QVERIFY(accessibleName.isValid());
    QVERIFY(accessibleName.write(QStringLiteral("Hide the message")));
    QCOMPARE(closeInterface->text(QAccessible::Name), QStringLiteral("Hide the message"));
    // the bar's message is in the tree too, as a static text
    QAccessibleInterface *label = QAccessible::queryAccessibleInterface(part(bar, "labelItem"));
    QVERIFY(label);
    QCOMPARE(label->role(), QAccessible::StaticText);
    QCOMPARE(label->text(QAccessible::Name), QStringLiteral("Supporting text"));
}

// The press action of assistive technology does what a click does
void tst_SnackBarAnimation::pressActionsOfTheButtons()
{
    for (const char *button : { "actionItem", "closeIconItem" }) {
        SteppedScene scene(::scene(false, buttonsProperties));
        QVERIFY(scene.isValid());
        QObject *bar = barOf(scene);
        call(scene, "openBar");
        scene.step(0);
        scene.step(250);
        QAccessibleInterface *interface =
                QAccessible::queryAccessibleInterface(buttonOf(part(bar, button)));
        QVERIFY(interface);
        QAccessibleActionInterface *actions = interface->actionInterface();
        QVERIFY(actions);
        QVERIFY(actions->actionNames().contains(QAccessibleActionInterface::pressAction()));
        actions->doAction(QAccessibleActionInterface::pressAction());
        scene.step(0);
        QCOMPARE(bar->property("pressed").toInt(), qstrcmp(button, "actionItem") == 0 ? 1 : 0);
        QVERIFY(!bar->property("opened").toBool());
        scene.step(250);
        QCOMPARE(bar->property("visible").toBool(), false);
    }
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SnackBarAnimation>(argc, argv);
}

#include "tst_snackbaranimation.moc"
