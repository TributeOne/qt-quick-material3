// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "bottomsheet/bottomsheetmotion.h"
#include "spring/springmotion.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"

#include <QtCore/QPointer>
#include <QtTest/QSignalSpy>

#include <algorithm>

using Material3::BottomSheetMotion;
using Material3::SpringDescription;
using Material3::SpringMotion;
using Material3::Springs;
using Material3::SpringSimulation;

// The style's BottomSheet with Material 3 Expressive at moments of its opening, its closing
// and after a drag, on the test's own clock (ink/steppedscene.h): the sheet comes and settles
// by the default spatial spring of the theme's motion scheme, goes by its fast effects
// spring, and its scrim comes and goes by its default effects spring (compose material3:
// BottomSheet.kt:135-141, 208-216; SheetDefaults.kt:289, 303; ModalBottomSheet.kt:143-150),
// where the sheet of Material 3 has its 250 and 200 ms (tst_bottomsheetanimation.cpp, whose
// scene this is). The numbers expected are those of the part's SpringSimulation for the
// springs of Springs; the sheet's number is its share above the bottom edge, as the source's
// route animation is.
class tst_BottomSheetSpring : public QObject
{
    Q_OBJECT

private slots:
    void releaseVelocity_data();
    void releaseVelocity();
    void opening_data();
    void opening();
    void surfaceFillsWhatTheSheetRisesBeyond();
    void openedWhenTheSpringRests_data();
    void openedWhenTheSpringRests();
    void closing_data();
    void closing();
    void openedWhileClosingKeepsItsVelocity();
    void dragFollowsThePointerAndTheSpringTakesItsVelocity();
    void closesByTheSpatialSpringAfterADrag();
    void scrimGoesWhenTheDragWouldClose();
    void handedVelocity_data();
    void handedVelocity();
    void sheetOnItsWayUpIsNotThePointers();
    void upwardFlickAtRestStartsNothing();
    void upwardFlickBelowTheHalfOnlySinks();
    void grabBeyondOpenKeepsThePlace();
    void pressOnTheSurfaceBeyondOpenIsInside();
    void heightChangesDuringASpring();
    void destroyedDuringASpring();
    void materialThreeWhileADragIsHeld();
    void levelChangesAtRunTime();
    void backToMaterialThreeWhileItOpens();
    void backToMaterialThreeWhileItCloses();
    void backToMaterialThreeAfterADragLetGo();
    void materialThreeMakesNothing();
};

static QByteArray scene(const QByteArray &theme)
{
    return "Item { id: root; width: 360; height: 640\n"
           "function openSheet() { sheet.open() }\n"
           "function closeSheet() { sheet.close() }\n"
           "function setExpressive(on) { sheet.Theme.styleVariant = on ? "
           "Theme.Material3Expressive : Theme.Material3 }\n"
           "function setContentHeight(height) { content.implicitHeight = height }\n"
           "BottomSheet { id: sheet; objectName: \"sheet\"\n"
           "Theme.platform: Theme.MacOS; Theme.brightness: Theme.Light\n"
            + theme
            + "\nItem { id: content; width: 360; implicitHeight: 200 } } }";
}

static const QByteArray expressive = "Theme.styleVariant: Theme.Material3Expressive";
static const QByteArray expressiveStandard = "Theme.styleVariant: Theme.Material3Expressive; "
                                             "Theme.motionScheme: Theme.StandardMotion";
static const QByteArray materialThree = "Theme.motionScheme: Theme.StandardMotion";

static void schemes()
{
    QTest::addColumn<QByteArray>("theme");
    QTest::addColumn<SpringDescription>("spatial");
    QTest::addColumn<SpringDescription>("fastEffects");
    QTest::addColumn<SpringDescription>("effects");
    QTest::newRow("expressive") << expressive << Springs::expressiveDefaultSpatial
                                << Springs::expressiveFastEffects
                                << Springs::expressiveDefaultEffects;
    QTest::newRow("standard") << expressiveStandard << Springs::standardDefaultSpatial
                              << Springs::standardFastEffects << Springs::standardDefaultEffects;
}

static QObject *sheetOf(const SteppedScene &scene)
{
    return scene.find<QObject>(QStringLiteral("sheet"));
}

static QQuickItem *surfaceOf(QObject *sheet)
{
    return sheet->property("background").value<QQuickItem *>();
}

static qreal topOf(QObject *sheet)
{
    return surfaceOf(sheet)->mapToScene(QPointF(0, 0)).y();
}

static void call(const SteppedScene &scene, const char *function)
{
    QVERIFY(QMetaObject::invokeMethod(scene.root(), function));
}

// The springs of a sheet, in the order it makes them: the sheet's and the scrim's
static SpringMotion *springOf(QObject *sheet, int index)
{
    const QList<SpringMotion *> springs =
            sheet->findChildren<SpringMotion *>(Qt::FindDirectChildrenOnly);
    return index < springs.size() ? springs.at(index) : nullptr;
}

// The drag of the sheet's surface, whose ended(velocity) tells the velocity of a release in
// pixels a second, downward positive
static QObject *dragOf(QObject *sheet)
{
    const QList<QObject *> all = surfaceOf(sheet)->findChildren<QObject *>();
    for (QObject *object : all) {
        if (QByteArray(object->metaObject()->className()).startsWith("VerticalDrag"))
            return object;
    }
    return nullptr;
}

static qreal scrimRed(qreal share)
{
    return 255.0 * (1.0 - 0.32 * share);
}

static constexpr qreal computedTolerance = 1e-6;

#define TOP_IS(sheet, value)                                                                  \
    QVERIFY2(qAbs(topOf(sheet) - (640.0 - 200.0 * (value))) < computedTolerance,              \
             qPrintable(QStringLiteral("%1, expected %2")                                     \
                                .arg(topOf(sheet), 0, 'g', 12)                                \
                                .arg(640.0 - 200.0 * (value), 0, 'g', 12)))

static void openFully(SteppedScene &scene)
{
    call(scene, "openSheet");
    scene.step(0);
    scene.step(2000);
    scene.step(16);
}

void tst_BottomSheetSpring::releaseVelocity_data()
{
    QTest::addColumn<qreal>("velocity");
    QTest::addColumn<qreal>("above");
    QTest::addColumn<qreal>("expected");
    // upwards, and downwards far from the bottom edge: as it is
    QTest::newRow("up") << -900.0 << 30.0 << -900.0;
    QTest::newRow("down, far") << 900.0 << 125.0 << 900.0;
    QTest::newRow("down, 400 above") << 2000.0 << 400.0 << 2000.0;
    // in the last 125 above the edge: times the square of the share (BottomSheet.kt:236-238)
    QTest::newRow("down, 100 above") << 1000.0 << 100.0 << 640.0;
    QTest::newRow("down, 50 above") << 1000.0 << 50.0 << 160.0;
    // not below 125 a second for what was that fast (BottomSheet.kt:244-246)
    QTest::newRow("down, 25 above") << 1000.0 << 25.0 << 125.0;
    QTest::newRow("down, at the edge") << 1000.0 << 0.0 << 125.0;
    QTest::newRow("slow, 50 above") << 100.0 << 50.0 << 16.0;
    // the system's fastest fling (BottomSheet.kt:222-224)
    QTest::newRow("faster than a fling") << 12000.0 << 300.0 << 8000.0;
    QTest::newRow("faster than a fling, up") << -12000.0 << 300.0 << -8000.0;
}

// What a drag hands the spring when it lets go (BottomSheet.kt:220-248)
void tst_BottomSheetSpring::releaseVelocity()
{
    QFETCH(qreal, velocity);
    QFETCH(qreal, above);
    QFETCH(qreal, expected);
    QCOMPARE(BottomSheetMotion::releaseVelocity(velocity, above), expected);
}

void tst_BottomSheetSpring::opening_data()
{
    schemes();
}

// show(): the sheet by the default spatial spring (SheetDefaults.kt:289 with
// BottomSheet.kt:135, 139), the scrim by the default effects spring
// (ModalBottomSheet.kt:146-150)
void tst_BottomSheetSpring::opening()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    QFETCH(SpringDescription, effects);
    SteppedScene scene(::scene(theme));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    QVERIFY(!springOf(sheet, 0));
    call(scene, "openSheet");
    scene.step(0);
    QCOMPARE(topOf(sheet), 640.0);
    const SpringSimulation rise(spatial, 0.0, 1.0, 0.0, true);
    const SpringSimulation fade(effects, 0.0, 1.0, 0.0, true);
    int elapsed = 0;
    qreal highest = 640.0;
    for (int step : { 8, 17, 25, 50, 60, 40, 50, 50 }) {
        scene.step(step);
        elapsed += step;
        TOP_IS(sheet, rise.x(elapsed / 1000.0));
        highest = std::min(highest, topOf(sheet));
        const QImage image = scene.grab();
        QVERIFY(qAbs(SteppedScene::colorAt(image, 10, 10).red()
                     - scrimRed(fade.x(elapsed / 1000.0)))
                <= 1.0);
    }
    // beyond open on its way: 0.015 of the 200 with the expressive scheme
    QVERIFY2(highest < 440.0, qPrintable(QString::number(highest)));
    QVERIFY(springOf(sheet, 0) && springOf(sheet, 1));
    QVERIFY(!springOf(sheet, 2));
}

// Compose scales the surface so that no gap opens below a sheet that bounces beyond open,
// and scales the content back (SheetDefaults.kt:758-782): the surface reaches the bottom
// edge, and the content rises with the sheet
void tst_BottomSheetSpring::surfaceFillsWhatTheSheetRisesBeyond()
{
    SteppedScene scene(::scene(expressive));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    call(scene, "openSheet");
    scene.step(0);
    const SpringSimulation rise(Springs::expressiveDefaultSpatial, 0.0, 1.0, 0.0, true);
    int elapsed = 0;
    qreal most = 0.0;
    for (int i = 0; i < 80; ++i) {
        scene.step(5);
        elapsed += 5;
        const qreal x = rise.x(elapsed / 1000.0);
        QQuickItem *surface = surfaceOf(sheet);
        const qreal beyond = std::max(0.0, x - 1.0) * 200.0;
        QVERIFY2(qAbs(surface->height() - (200.0 + beyond)) < computedTolerance,
                 qPrintable(QString::number(surface->height(), 'g', 12)));
        QVERIFY(qAbs(topOf(sheet) + surface->height() - 640.0) < computedTolerance
                || x < 1.0);
        QQuickItem *content = sheet->property("contentItem").value<QQuickItem *>();
        QVERIFY(qAbs(content->mapToScene(QPointF(0, 0)).y() - topOf(sheet)) < computedTolerance);
        QCOMPARE(content->height(), 200.0);
        most = std::max(most, beyond);
    }
    QVERIFY2(most > 2.9 && most < 3.1, qPrintable(QString::number(most)));
    scene.step(2000);
    QCOMPARE(surfaceOf(sheet)->height(), 200.0);
}

void tst_BottomSheetSpring::openedWhenTheSpringRests_data()
{
    schemes();
}

void tst_BottomSheetSpring::openedWhenTheSpringRests()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, spatial);
    SteppedScene scene(::scene(theme));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    const QSignalSpy opened(sheet, SIGNAL(opened()));
    call(scene, "openSheet");
    scene.step(0);
    const int rest = SpringMotion::restTime(spatial, 0.0, 1.0, 0.0);
    QVERIFY2(rest > 250 && rest < 1000, qPrintable(QString::number(rest)));
    scene.step(rest - 1);
    QCOMPARE(opened.size(), 0);
    QVERIFY(topOf(sheet) != 440.0);
    scene.step(1);
    QCOMPARE(opened.size(), 1);
    QCOMPARE(topOf(sheet), 440.0);
    scene.step(500);
    QCOMPARE(topOf(sheet), 440.0);
    QCOMPARE(opened.size(), 1);
}

void tst_BottomSheetSpring::closing_data()
{
    schemes();
}

// hide(): the sheet by the fast effects spring (SheetDefaults.kt:303 with BottomSheet.kt:136,
// 140), which does not go beyond its end; the scrim by the default effects spring
void tst_BottomSheetSpring::closing()
{
    QFETCH(QByteArray, theme);
    QFETCH(SpringDescription, fastEffects);
    QFETCH(SpringDescription, effects);
    SteppedScene scene(::scene(theme));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    QCOMPARE(topOf(sheet), 440.0);
    const QSignalSpy closed(sheet, SIGNAL(closed()));
    call(scene, "closeSheet");
    scene.step(0);
    const SpringSimulation sink(fastEffects, 1.0, 0.0, 0.0, true);
    const SpringSimulation fade(effects, 1.0, 0.0, 0.0, true);
    const int rest = SpringMotion::restTime(fastEffects, 1.0, 0.0, 0.0);
    QVERIFY2(rest > 100 && rest < 600, qPrintable(QString::number(rest)));
    int elapsed = 0;
    for (int step : { 8, 17, 25, 50 }) {
        scene.step(step);
        elapsed += step;
        TOP_IS(sheet, sink.x(elapsed / 1000.0));
        const QImage image = scene.grab();
        QVERIFY(qAbs(SteppedScene::colorAt(image, 10, 10).red()
                     - scrimRed(fade.x(elapsed / 1000.0)))
                <= 1.0);
        QCOMPARE(sheet->property("visible").toBool(), true);
    }
    scene.step(rest - elapsed - 1);
    QCOMPARE(closed.size(), 0);
    scene.step(1);
    QCOMPARE(closed.size(), 1);
    QCOMPARE(sheet->property("visible").toBool(), false);
}

// Opened again while it closes, the sheet turns round with the velocity it has
void tst_BottomSheetSpring::openedWhileClosingKeepsItsVelocity()
{
    SteppedScene scene(::scene(expressive));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    const QSignalSpy closed(sheet, SIGNAL(closed()));
    call(scene, "closeSheet");
    scene.step(0);
    scene.step(30);
    const SpringSimulation sink(Springs::expressiveFastEffects, 1.0, 0.0, 0.0, true);
    const qreal place = sink.x(0.030);
    const qreal velocity = sink.dx(0.030);
    TOP_IS(sheet, place);
    QVERIFY(velocity < -5.0);

    call(scene, "openSheet");
    scene.step(0);
    TOP_IS(sheet, place);
    const SpringSimulation rise(Springs::expressiveDefaultSpatial, place, 1.0, velocity, true);
    scene.step(4);
    TOP_IS(sheet, rise.x(0.004));
    // still downwards for a moment
    QVERIFY(topOf(sheet) > 640.0 - 200.0 * place);
    scene.step(60);
    TOP_IS(sheet, rise.x(0.064));
    scene.step(2000);
    QCOMPARE(topOf(sheet), 440.0);
    QCOMPARE(sheet->property("opened").toBool(), true);
    QCOMPARE(closed.size(), 0);
}

// The sheet is the pointer's while it is dragged, without a spring. When the pointer lets go
// above the half, the default spatial spring takes the sheet back up from there with the
// velocity of the release (BottomSheet.kt:208-216, 253).
void tst_BottomSheetSpring::dragFollowsThePointerAndTheSpringTakesItsVelocity()
{
    SteppedScene scene(::scene(expressive));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    QWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 500));
    // the move that starts the drag is not counted
    QTest::mouseMove(window, QPoint(180, 502), 100);
    for (int y = 504; y <= 542; y += 2) {
        QTest::mouseMove(window, QPoint(180, y), 100);
        QCOMPARE(topOf(sheet), 440.0 + (y - 502));
    }
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(100);
    QCOMPARE(topOf(sheet), 480.0);
    SpringMotion *spring = springOf(sheet, 0);
    QVERIFY(spring);
    QVERIFY(!spring->property("running").toBool());
    QObject *drag = dragOf(sheet);
    QVERIFY(drag);
    const QSignalSpy released(drag, SIGNAL(ended(double)));

    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 542), 100);
    QVERIFY(spring->property("running").toBool());
    QCOMPARE(spring->value(), 0.8);
    QCOMPARE(spring->target(), 1.0);
    QCOMPARE(spring->spring(), Springs::expressiveDefaultSpatial);
    // downwards at the release: the share above the edge was shrinking. What the drag told,
    // as BottomSheetMotion hands it over, in shares of the sheet's height
    QCOMPARE(released.size(), 1);
    const qreal pointer = released.first().first().toDouble();
    QVERIFY2(pointer > 5.0 && pointer < 125.0, qPrintable(QString::number(pointer)));
    const qreal velocity = spring->velocity();
    QCOMPARE(velocity, -BottomSheetMotion::handedVelocity(pointer, 160.0, false) / 200.0);
    QCOMPARE(velocity, -pointer / 200.0);
    const SpringSimulation rise(Springs::expressiveDefaultSpatial, 0.8, 1.0, velocity, true);
    scene.step(0);
    int elapsed = 0;
    for (int step : { 8, 17, 25, 50, 100 }) {
        scene.step(step);
        elapsed += step;
        TOP_IS(sheet, rise.x(elapsed / 1000.0));
    }
    scene.step(2000);
    QCOMPARE(topOf(sheet), 440.0);
    QVERIFY(sheet->property("opened").toBool());
}

// Below the half the sheet closes, as with Material 3; the default spatial spring takes it
// down with the velocity of the release, as Compose settles a sheet that was let go
// (BottomSheet.kt:137, 141, 253), not the spring of hide()
void tst_BottomSheetSpring::closesByTheSpatialSpringAfterADrag()
{
    SteppedScene scene(::scene(expressive));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    const QSignalSpy closed(sheet, SIGNAL(closed()));
    QWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 500));
    for (int moved = 2; moved <= 122; moved += 2)
        QTest::mouseMove(window, QPoint(180, 500 + moved), 100);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(topOf(sheet), 560.0);
    QObject *drag = dragOf(sheet);
    QVERIFY(drag);
    const QSignalSpy released(drag, SIGNAL(ended(double)));
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 622), 100);
    SpringMotion *spring = springOf(sheet, 0);
    SpringMotion *scrim = springOf(sheet, 1);
    QVERIFY(spring && scrim);
    QCOMPARE(spring->target(), 0.0);
    QCOMPARE(spring->spring(), Springs::expressiveDefaultSpatial);
    QCOMPARE(released.size(), 1);
    const qreal pointer = released.first().first().toDouble();
    QVERIFY2(pointer > 5.0 && pointer < 125.0, qPrintable(QString::number(pointer)));
    const qreal velocity = spring->velocity();
    // 80 above the edge, in the last 125: less by the square of the share
    QCOMPARE(velocity, -BottomSheetMotion::handedVelocity(pointer, 80.0, true) / 200.0);
    QCOMPARE(velocity, -pointer * (80.0 / 125.0) * (80.0 / 125.0) / 200.0);
    const SpringSimulation sink(Springs::expressiveDefaultSpatial, 0.4, 0.0, velocity, true);
    // The way is over when the sheet is below the edge and the scrim has gone, or when the
    // spring rests, whichever comes first: what the spring does below the edge nobody sees
    const int rest = SpringMotion::restTime(Springs::expressiveDefaultSpatial, 0.4, 0.0, velocity);
    const int out = SpringMotion::passTime(Springs::expressiveDefaultSpatial, 0.4, 0.0, velocity);
    const int faded = SpringMotion::restTime(Springs::expressiveDefaultEffects, scrim->value(),
                                             0.0, scrim->velocity());
    QVERIFY2(out > 50 && out < faded && faded < rest,
             qPrintable(QStringLiteral("%1 %2 %3").arg(out).arg(faded).arg(rest)));
    QVERIFY(sink.x(out / 1000.0) <= 0.0 && sink.x((out - 1) / 1000.0) > 0.0);
    const int over = std::min(rest, std::max(out, faded));
    scene.step(0);
    int elapsed = 0;
    for (int step : { 8, 17, 25, 50 }) {
        scene.step(step);
        elapsed += step;
        TOP_IS(sheet, sink.x(elapsed / 1000.0));
    }
    scene.step(over - elapsed - 1);
    QCOMPARE(closed.size(), 0);
    scene.step(1);
    QCOMPARE(closed.size(), 1);
    QCOMPARE(sheet->property("visible").toBool(), false);
}

// Compose's scrim goes when the sheet's target is hidden (ModalBottomSheet.kt:143-150),
// which a drag makes it before it lets go; here that is where the source's rule would close
// the sheet, below the half
void tst_BottomSheetSpring::scrimGoesWhenTheDragWouldClose()
{
    SteppedScene scene(::scene(expressive));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    SpringMotion *scrim = springOf(sheet, 1);
    QVERIFY(scrim);
    QCOMPARE(scrim->value(), 1.0);
    QWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 500));
    for (int moved = 2; moved <= 100; moved += 2)
        QTest::mouseMove(window, QPoint(180, 500 + moved), 100);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(50);
    // 98 down: still above the half, the scrim is whole
    QCOMPARE(scrim->value(), 1.0);
    QCOMPARE(scrim->target(), 1.0);
    QTest::mouseMove(window, QPoint(180, 610), 100);
    QCOMPARE(scrim->target(), 0.0);
    const SpringSimulation fade(Springs::expressiveDefaultEffects, 1.0, 0.0, 0.0, true);
    scene.step(0);
    scene.step(40);
    QCOMPARE(scrim->value(), fade.x(0.040));
    const QImage image = scene.grab();
    QVERIFY(qAbs(SteppedScene::colorAt(image, 10, 10).red() - scrimRed(fade.x(0.040))) <= 1.0);
    // and comes back when the pointer is above the half again
    QTest::mouseMove(window, QPoint(180, 560), 100);
    QCOMPARE(scrim->target(), 1.0);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 560), 100);
    scene.step(0);
    scene.step(2000);
    QCOMPARE(scrim->value(), 1.0);
    QCOMPARE(topOf(sheet), 440.0);
}

void tst_BottomSheetSpring::handedVelocity_data()
{
    QTest::addColumn<qreal>("velocity");
    QTest::addColumn<qreal>("above");
    QTest::addColumn<bool>("closes");
    QTest::addColumn<qreal>("expected");
    // towards where the sheet goes: what releaseVelocity() makes of it
    QTest::newRow("up, opens") << -900.0 << 150.0 << false << -900.0;
    QTest::newRow("down, closes") << 900.0 << 150.0 << true << 900.0;
    QTest::newRow("down near the edge, closes") << 1000.0 << 50.0 << true << 160.0;
    // away from it and as fast as Compose's fling, 125 a second: Compose would settle the
    // other way, so the source's rule and the fling disagree, and nothing is handed over
    QTest::newRow("up, closes") << -900.0 << 80.0 << true << 0.0;
    QTest::newRow("up at the threshold, closes") << -125.0 << 80.0 << true << 0.0;
    QTest::newRow("down, opens") << 300.0 << 150.0 << false << 0.0;
    QTest::newRow("down at the threshold, opens") << 125.0 << 150.0 << false << 0.0;
    // slower than that, Compose goes by the place too
    QTest::newRow("slowly up, closes") << -100.0 << 80.0 << true << -100.0;
    QTest::newRow("slowly down, opens") << 100.0 << 150.0 << false << 100.0;
    QTest::newRow("at rest") << 0.0 << 150.0 << false << 0.0;
}

void tst_BottomSheetSpring::handedVelocity()
{
    QFETCH(qreal, velocity);
    QFETCH(qreal, above);
    QFETCH(bool, closes);
    QFETCH(qreal, expected);
    QCOMPARE(BottomSheetMotion::handedVelocity(velocity, above, closes), expected);
}

// Compose's sheet takes no drag until it has settled where it is shown (BottomSheet.kt:332
// with SheetDefaults.kt:198-202): a pointer on a sheet on its way up does not move it, the
// spring goes on without a step, and opened() comes when it rests
void tst_BottomSheetSpring::sheetOnItsWayUpIsNotThePointers()
{
    SteppedScene scene(::scene(expressive));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    const QSignalSpy opened(sheet, SIGNAL(opened()));
    call(scene, "openSheet");
    scene.step(0);
    const SpringSimulation rise(Springs::expressiveDefaultSpatial, 0.0, 1.0, 0.0, true);
    const int rest = SpringMotion::restTime(Springs::expressiveDefaultSpatial, 0.0, 1.0, 0.0);
    int elapsed = 150;
    scene.step(elapsed);
    TOP_IS(sheet, rise.x(elapsed / 1000.0));
    QWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 630));
    QTest::mouseMove(window, QPoint(180, 632), 20);
    TOP_IS(sheet, rise.x(elapsed / 1000.0));
    qreal last = topOf(sheet);
    for (int y = 636; y <= 660; y += 4) {
        QTest::mouseMove(window, QPoint(180, y), 20);
        scene.step(8);
        elapsed += 8;
        TOP_IS(sheet, rise.x(elapsed / 1000.0));
        // no more than the spring goes in a picture
        QVERIFY2(qAbs(topOf(sheet) - last) < 12.0, qPrintable(QString::number(topOf(sheet))));
        last = topOf(sheet);
    }
    SKIP_IF_ACTIVATION_LOST(scene);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 660), 20);
    for (; elapsed < rest - 1; ++elapsed) {
        scene.step(1);
        TOP_IS(sheet, rise.x((elapsed + 1) / 1000.0));
        QVERIFY(qAbs(topOf(sheet) - last) < 2.0);
        last = topOf(sheet);
    }
    QCOMPARE(opened.size(), 0);
    scene.step(1);
    QCOMPARE(opened.size(), 1);
    QCOMPARE(topOf(sheet), 440.0);
    QCOMPARE(sheet->property("visible").toBool(), true);

    // once it is open it is the pointer's
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 500));
    QTest::mouseMove(window, QPoint(180, 502), 100);
    QTest::mouseMove(window, QPoint(180, 512), 100);
    QCOMPARE(topOf(sheet), 450.0);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 512), 100);
}

// A sheet that is on its anchor is not animated, whatever the velocity (compose foundation
// 1.12.0: gestures/AnchoredDraggable.kt:1344-1346): a flick upwards on a sheet that is open
// and at rest moves nothing
void tst_BottomSheetSpring::upwardFlickAtRestStartsNothing()
{
    SteppedScene scene(::scene(expressive));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    SpringMotion *spring = springOf(sheet, 0);
    QVERIFY(spring);
    QObject *drag = dragOf(sheet);
    QVERIFY(drag);
    const QSignalSpy released(drag, SIGNAL(ended(double)));
    QWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 600));
    for (int y = 590; y >= 520; y -= 10)
        QTest::mouseMove(window, QPoint(180, y), 10);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(topOf(sheet), 440.0);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 520), 10);
    QCOMPARE(released.size(), 1);
    QVERIFY2(released.first().first().toDouble() < -300.0,
             qPrintable(QString::number(released.first().first().toDouble())));
    QVERIFY(!spring->property("running").toBool());
    scene.step(0);
    for (int i = 0; i < 60; ++i) {
        scene.step(8);
        QCOMPARE(topOf(sheet), 440.0);
        QCOMPARE(surfaceOf(sheet)->height(), 200.0);
    }
    QVERIFY(sheet->property("opened").toBool());
}

// Below the half the source's rule closes the sheet, also when the pointer was going up
// fast; Compose would open it. The spring gets no velocity then, and the sheet only sinks.
void tst_BottomSheetSpring::upwardFlickBelowTheHalfOnlySinks()
{
    SteppedScene scene(::scene(expressive));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    QObject *drag = dragOf(sheet);
    QVERIFY(drag);
    const QSignalSpy released(drag, SIGNAL(ended(double)));
    QWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 450));
    for (int moved = 2; moved <= 142; moved += 2)
        QTest::mouseMove(window, QPoint(180, 450 + moved), 100);
    for (int y = 582; y >= 572; y -= 10)
        QTest::mouseMove(window, QPoint(180, y), 10);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    // 120 down: 0.4 above the edge
    QCOMPARE(topOf(sheet), 560.0);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 572), 10);
    QCOMPARE(released.size(), 1);
    QVERIFY2(released.first().first().toDouble() < -300.0,
             qPrintable(QString::number(released.first().first().toDouble())));
    SpringMotion *spring = springOf(sheet, 0);
    QVERIFY(spring);
    QCOMPARE(spring->target(), 0.0);
    QCOMPARE(spring->velocity(), 0.0);
    scene.step(0);
    qreal last = topOf(sheet);
    for (int i = 0; i < 40 && sheet->property("visible").toBool(); ++i) {
        scene.step(4);
        QVERIFY2(topOf(sheet) >= last, qPrintable(QString::number(topOf(sheet))));
        last = topOf(sheet);
    }
}

// A pointer that takes a sheet which is beyond open for a moment has it where it is: nothing
// steps when the drag begins, and the way down counts from there. (Compose's first move
// puts the sheet on its anchor at once, compose foundation 1.12.0:
// gestures/AnchoredDraggable.kt:1235.) Upwards it does not go further.
void tst_BottomSheetSpring::grabBeyondOpenKeepsThePlace()
{
    SteppedScene scene(::scene(expressive));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    SpringMotion *spring = springOf(sheet, 0);
    QVERIFY(spring);
    QWindow *window = scene.root()->window();
    // thrown upwards from a little below open
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 500));
    for (int moved = 2; moved <= 42; moved += 2)
        QTest::mouseMove(window, QPoint(180, 500 + moved), 100);
    for (int y = 532; y >= 522; y -= 10)
        QTest::mouseMove(window, QPoint(180, y), 10);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 522), 10);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY(spring->velocity() > 1.0);
    int steps = 0;
    while (spring->velocity() > 0.0 && steps < 1000) {
        scene.step(1);
        ++steps;
    }
    // at its highest, some pixels beyond open
    const qreal beyond = (spring->value() - 1.0) * 200.0;
    QVERIFY2(beyond > 3.0, qPrintable(QString::number(beyond)));
    const qreal top = topOf(sheet);
    QVERIFY(qAbs(top - (440.0 - beyond)) < computedTolerance);

    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 500));
    QCOMPARE(topOf(sheet), top);
    // the move that starts the drag
    QTest::mouseMove(window, QPoint(180, 502), 100);
    QCOMPARE(topOf(sheet), top);
    QVERIFY(!spring->property("running").toBool());
    scene.step(50);
    QCOMPARE(topOf(sheet), top);
    QVERIFY(qAbs(surfaceOf(sheet)->height() - (200.0 + beyond)) < computedTolerance);
    // upwards it stays, downwards it follows from where it is
    QTest::mouseMove(window, QPoint(180, 498), 100);
    QCOMPARE(topOf(sheet), top);
    QTest::mouseMove(window, QPoint(180, 500), 100);
    QVERIFY(qAbs(topOf(sheet) - (top + 2.0)) < computedTolerance);
    QTest::mouseMove(window, QPoint(180, 520), 100);
    QVERIFY(qAbs(topOf(sheet) - (top + 22.0)) < computedTolerance);
    QCOMPARE(surfaceOf(sheet)->height(), 200.0);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 520), 100);
    scene.step(0);
    scene.step(2000);
    QCOMPARE(topOf(sheet), 440.0);
}

// While the sheet is beyond open its surface reaches down to the bottom edge; a tap there is
// one on the sheet and not one beside it, which would close it
void tst_BottomSheetSpring::pressOnTheSurfaceBeyondOpenIsInside()
{
    SteppedScene scene(::scene(expressive));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    SpringMotion *spring = springOf(sheet, 0);
    QVERIFY(spring);
    QWindow *window = scene.root()->window();
    // thrown upwards from a little below open, as in grabBeyondOpenKeepsThePlace()
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 500));
    for (int moved = 2; moved <= 42; moved += 2)
        QTest::mouseMove(window, QPoint(180, 500 + moved), 100);
    for (int y = 532; y >= 522; y -= 10)
        QTest::mouseMove(window, QPoint(180, y), 10);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 522), 10);
    scene.step(0);
    int steps = 0;
    while (spring->velocity() > 0.0 && steps < 1000) {
        scene.step(1);
        ++steps;
    }
    QVERIFY2(topOf(sheet) < 437.0, qPrintable(QString::number(topOf(sheet))));
    QVERIFY(sheet->property("opened").toBool());
    // in the last pixels above the edge, below where the sheet's own height ends
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 639));
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(2000);
    QCOMPARE(sheet->property("visible").toBool(), true);
    QCOMPARE(sheet->property("opened").toBool(), true);
    QCOMPARE(topOf(sheet), 440.0);
}

// The spring's number is a share of the sheet's height: content that grows on the way makes
// the sheet higher at once, and the spring goes on
void tst_BottomSheetSpring::heightChangesDuringASpring()
{
    SteppedScene scene(::scene(expressive));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    const QSignalSpy opened(sheet, SIGNAL(opened()));
    call(scene, "openSheet");
    scene.step(0);
    const SpringSimulation rise(Springs::expressiveDefaultSpatial, 0.0, 1.0, 0.0, true);
    const int rest = SpringMotion::restTime(Springs::expressiveDefaultSpatial, 0.0, 1.0, 0.0);
    scene.step(100);
    TOP_IS(sheet, rise.x(0.100));
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "setContentHeight", Q_ARG(QVariant, 300)));
    scene.step(0);
    SpringMotion *spring = springOf(sheet, 0);
    QVERIFY(spring);
    QCOMPARE(spring->value(), rise.x(0.100));
    QVERIFY(qAbs(topOf(sheet) - (640.0 - 300.0 * rise.x(0.100))) < computedTolerance);
    int elapsed = 100;
    for (int step : { 8, 40, 120 }) {
        scene.step(step);
        elapsed += step;
        const qreal x = rise.x(elapsed / 1000.0);
        QVERIFY2(qAbs(topOf(sheet) - (640.0 - 300.0 * x)) < computedTolerance,
                 qPrintable(QString::number(topOf(sheet), 'g', 12)));
        // beyond open: the surface down to the edge
        QVERIFY(qAbs(surfaceOf(sheet)->height() - 300.0 * std::max(1.0, x)) < computedTolerance);
    }
    scene.step(rest - elapsed - 1);
    QCOMPARE(opened.size(), 0);
    scene.step(1);
    QCOMPARE(opened.size(), 1);
    QCOMPARE(topOf(sheet), 340.0);
}

// A sheet that goes while its springs are on their way takes them along
void tst_BottomSheetSpring::destroyedDuringASpring()
{
    SteppedScene scene(
            "Item { id: root; width: 360; height: 640\n"
            "function openSheet() { (loader.item as BottomSheet).open() }\n"
            "function drop() { loader.active = false }\n"
            "Loader { id: loader; sourceComponent: BottomSheet {\n"
            "Theme.styleVariant: Theme.Material3Expressive\n"
            "Item { width: 360; implicitHeight: 200 } } } }");
    QVERIFY(scene.isValid());
    call(scene, "openSheet");
    scene.step(0);
    scene.step(100);
    QPointer<SpringMotion> spring = scene.root()->findChild<SpringMotion *>();
    QVERIFY(spring);
    QVERIFY(spring->property("running").toBool());
    call(scene, "drop");
    scene.step(0);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!spring);
    for (int i = 0; i < 20; ++i)
        scene.step(16);
}

// The level changes while the pointer holds the sheet: the sheet stays under the pointer, the
// scrim does not step, and the sheet goes back up in the time of Material 3
void tst_BottomSheetSpring::materialThreeWhileADragIsHeld()
{
    SteppedScene scene(::scene(expressive));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    SpringMotion *spring = springOf(sheet, 0);
    QVERIFY(spring);
    QWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 500));
    for (int moved = 2; moved <= 42; moved += 2)
        QTest::mouseMove(window, QPoint(180, 500 + moved), 100);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(topOf(sheet), 480.0);
    const int red = SteppedScene::colorAt(scene.grab(), 10, 10).red();
    QVERIFY(qAbs(red - scrimRed(1.0)) <= 1.0);

    QVERIFY(QMetaObject::invokeMethod(scene.root(), "setExpressive", Q_ARG(QVariant, false)));
    scene.step(16);
    QCOMPARE(topOf(sheet), 480.0);
    QCOMPARE(SteppedScene::colorAt(scene.grab(), 10, 10).red(), red);
    QTest::mouseMove(window, QPoint(180, 552), 100);
    scene.step(16);
    QCOMPARE(topOf(sheet), 490.0);
    // the scrim does not step to the share Material 3 would show at this place
    QCOMPARE(SteppedScene::colorAt(scene.grab(), 10, 10).red(), red);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 552), 100);
    QVERIFY(!spring->property("running").toBool());
    scene.step(0);
    scene.step(1);
    QVERIFY2(qAbs(SteppedScene::colorAt(scene.grab(), 10, 10).red() - red) <= 1,
             qPrintable(QString::number(SteppedScene::colorAt(scene.grab(), 10, 10).red())));
    // 0.75 above the edge: 62 ms of the 250 are left (bottom_sheet.dart:344, 806)
    scene.step(BottomSheetMotion::forwardDuration(0.75) - 2);
    QVERIFY(topOf(sheet) > 440.0);
    scene.step(1);
    QCOMPARE(topOf(sheet), 440.0);
    QCOMPARE(SteppedScene::colorAt(scene.grab(), 10, 10).red(), red);

    // and it closes as a sheet of Material 3: 200 ms
    const QSignalSpy closed(sheet, SIGNAL(closed()));
    call(scene, "closeSheet");
    scene.step(0);
    scene.step(199);
    QCOMPARE(closed.size(), 0);
    scene.step(1);
    QCOMPARE(closed.size(), 1);
}

// The level and the scheme are asked when a way begins
void tst_BottomSheetSpring::levelChangesAtRunTime()
{
    SteppedScene scene(::scene(materialThree));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    // Material 3: the numbers of tst_bottomsheetanimation.cpp
    call(scene, "openSheet");
    scene.step(0);
    scene.step(25);
    TOP_IS(sheet, 0.305466652);
    scene.step(225);
    QCOMPARE(topOf(sheet), 440.0);
    QVERIFY(!springOf(sheet, 0));

    // Material 3 Expressive while it is open: it closes by the spring
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "setExpressive", Q_ARG(QVariant, true)));
    scene.step(16);
    QCOMPARE(topOf(sheet), 440.0);
    call(scene, "closeSheet");
    scene.step(0);
    const SpringSimulation sink(Springs::standardFastEffects, 1.0, 0.0, 0.0, true);
    scene.step(40);
    TOP_IS(sheet, sink.x(0.040));
    scene.step(2000);
    QCOMPARE(sheet->property("visible").toBool(), false);

    // and opens by it
    call(scene, "openSheet");
    scene.step(0);
    const SpringSimulation rise(Springs::standardDefaultSpatial, 0.0, 1.0, 0.0, true);
    scene.step(40);
    TOP_IS(sheet, rise.x(0.040));
    scene.step(2000);
    QCOMPARE(topOf(sheet), 440.0);

    // Material 3 again: 200 ms back along the curve, and 250 ms up
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "setExpressive", Q_ARG(QVariant, false)));
    scene.step(16);
    QCOMPARE(topOf(sheet), 440.0);
    call(scene, "closeSheet");
    scene.step(0);
    scene.step(100);
    TOP_IS(sheet, 0.839332700);
    scene.step(100);
    QCOMPARE(sheet->property("visible").toBool(), false);
    call(scene, "openSheet");
    scene.step(0);
    scene.step(100);
    TOP_IS(sheet, 0.755372480);
    const QImage image = scene.grab();
    QVERIFY(qAbs(SteppedScene::colorAt(image, 10, 10).red() - scrimRed(0.681516769)) <= 1.0);
    scene.step(150);
    QCOMPARE(topOf(sheet), 440.0);
    QVERIFY(sheet->property("opened").toBool());
}

// A sheet of Material 3 makes no spring, whatever it does
void tst_BottomSheetSpring::materialThreeMakesNothing()
{
    SteppedScene scene(::scene(materialThree));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    const qsizetype children = sheet->children().size();
    call(scene, "openSheet");
    scene.step(0);
    scene.step(250);
    QWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 500));
    for (int moved = 2; moved <= 42; moved += 2)
        QTest::mouseMove(window, QPoint(180, 500 + moved), 100);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 542), 100);
    scene.step(0);
    scene.step(50);
    QCOMPARE(topOf(sheet), 440.0);
    QCOMPARE(surfaceOf(sheet)->height(), 200.0);
    call(scene, "closeSheet");
    scene.step(0);
    scene.step(200);
    QCOMPARE(sheet->property("visible").toBool(), false);
    QVERIFY(sheet->findChildren<SpringMotion *>().isEmpty());
    QCOMPARE(sheet->children().size(), children);
}

// The red of the scrim in the corner of the window, where no sheet is
static int scrimShown(SteppedScene &scene)
{
    return SteppedScene::colorAt(scene.grab(), 10, 10).red();
}

// Steps the scene in milliseconds and tells the largest step of the sheet's top, in pixels,
// and of the scrim's red, in levels, between two of them
static void watch(SteppedScene &scene, QObject *sheet, int milliseconds, qreal *top, int *red)
{
    qreal lastTop = topOf(sheet);
    int lastRed = scrimShown(scene);
    for (int i = 0; i < milliseconds; ++i) {
        scene.step(1);
        if (!sheet->property("visible").toBool())
            break;
        *top = std::max(*top, qAbs(topOf(sheet) - lastTop));
        *red = std::max(*red, qAbs(scrimShown(scene) - lastRed));
        lastTop = topOf(sheet);
        lastRed = scrimShown(scene);
    }
}

// No more than a sheet of 200 travels in a millisecond on any of its ways, and a scrim of 82
// levels in one
static constexpr qreal tickOfTheSheet = 4.0;
static constexpr int tickOfTheScrim = 4;

// The level goes back to Material 3 while the sheet of Material 3 Expressive opens, and the
// sheet is closed then: nothing steps, and it tells once that it is closed
void tst_BottomSheetSpring::backToMaterialThreeWhileItOpens()
{
    SteppedScene scene(::scene(expressive));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    const QSignalSpy opened(sheet, SIGNAL(opened()));
    const QSignalSpy closed(sheet, SIGNAL(closed()));
    call(scene, "openSheet");
    scene.step(0);
    scene.step(60);
    const qreal top = topOf(sheet);
    const int red = scrimShown(scene);
    QVERIFY(top > 450 && top < 630);
    // the scrim is seen there, on its way
    QVERIFY2(red < 250 && red > 180, qPrintable(QString::number(red)));
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "setExpressive", Q_ARG(QVariant, false)));
    call(scene, "closeSheet");
    scene.step(0);
    QVERIFY2(qAbs(topOf(sheet) - top) <= tickOfTheSheet, qPrintable(QString::number(topOf(sheet))));
    QVERIFY(qAbs(scrimShown(scene) - red) <= tickOfTheScrim);
    qreal step = 0;
    int fade = 0;
    watch(scene, sheet, 1500, &step, &fade);
    QVERIFY2(step <= tickOfTheSheet, qPrintable(QString::number(step)));
    QVERIFY2(fade <= tickOfTheScrim, qPrintable(QString::number(fade)));
    scene.step(16);
    QCOMPARE(sheet->property("visible").toBool(), false);
    QCOMPARE(opened.size(), 0);
    QCOMPARE(closed.size(), 1);
}

// The same while it closes and its scrim fades, and it is opened again then
void tst_BottomSheetSpring::backToMaterialThreeWhileItCloses()
{
    SteppedScene scene(::scene(expressive));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    const QSignalSpy opened(sheet, SIGNAL(opened()));
    const QSignalSpy closed(sheet, SIGNAL(closed()));
    call(scene, "closeSheet");
    scene.step(0);
    scene.step(30);
    SpringMotion *scrim = springOf(sheet, 1);
    QVERIFY(scrim && scrim->isMoving());
    const qreal top = topOf(sheet);
    const int red = scrimShown(scene);
    QVERIFY(top > 445 && top < 630);
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "setExpressive", Q_ARG(QVariant, false)));
    call(scene, "openSheet");
    scene.step(0);
    QVERIFY2(qAbs(topOf(sheet) - top) <= tickOfTheSheet, qPrintable(QString::number(topOf(sheet))));
    QVERIFY(qAbs(scrimShown(scene) - red) <= tickOfTheScrim);
    qreal step = 0;
    int fade = 0;
    watch(scene, sheet, 1500, &step, &fade);
    QVERIFY2(step <= tickOfTheSheet, qPrintable(QString::number(step)));
    QVERIFY2(fade <= tickOfTheScrim, qPrintable(QString::number(fade)));
    scene.step(16);
    QCOMPARE(topOf(sheet), 440.0);
    QCOMPARE(opened.size(), 1);
    QCOMPARE(closed.size(), 0);
}

// The same after a drag let the sheet go and its spring takes it down
void tst_BottomSheetSpring::backToMaterialThreeAfterADragLetGo()
{
    SteppedScene scene(::scene(expressive));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    const QSignalSpy opened(sheet, SIGNAL(opened()));
    const QSignalSpy closed(sheet, SIGNAL(closed()));
    QWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 500));
    for (int moved = 2; moved <= 122; moved += 2)
        QTest::mouseMove(window, QPoint(180, 500 + moved), 100);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 622), 100);
    scene.step(0);
    scene.step(20);
    const qreal top = topOf(sheet);
    const int red = scrimShown(scene);
    QVERIFY(top > 560 && top < 640);
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "setExpressive", Q_ARG(QVariant, false)));
    call(scene, "openSheet");
    scene.step(0);
    QVERIFY2(qAbs(topOf(sheet) - top) <= tickOfTheSheet, qPrintable(QString::number(topOf(sheet))));
    QVERIFY(qAbs(scrimShown(scene) - red) <= tickOfTheScrim);
    qreal step = 0;
    int fade = 0;
    watch(scene, sheet, 1500, &step, &fade);
    QVERIFY2(step <= tickOfTheSheet, qPrintable(QString::number(step)));
    QVERIFY2(fade <= tickOfTheScrim, qPrintable(QString::number(fade)));
    scene.step(16);
    QCOMPARE(topOf(sheet), 440.0);
    QCOMPARE(opened.size(), 1);
    QCOMPARE(closed.size(), 0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_BottomSheetSpring>(argc, argv);
}

#include "tst_bottomsheetspring.moc"
