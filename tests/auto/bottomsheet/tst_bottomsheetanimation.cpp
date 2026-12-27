// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "bottomsheet/bottomsheetmotion.h"

#include <QtGui/QAccessible>
#include <QtTest/QSignalSpy>

using Material3::BottomSheetMotion;

// The style's BottomSheet at moments of its opening, its closing and the motion after a
// drag, on the test's own clock (ink/steppedscene.h): the sheet's surface, which is its
// background, and the pixels of its scrim. And the drag handle for assistive technology.
//
// The source (bottom_sheet.dart): the route's controller runs forward in 250 ms and back
// in 200 ms (lines 29-30), the sheet's top is the window's height less the sheet's height
// times the curved value (lines 653-655), the curve is legacyDecelerate both ways (lines
// 31, 721-725), linear while dragged, and Split(value at the release) after a drag that
// goes back up (lines 764-807); the scrim is the color scheme's scrim at 32 %
// (generated/bottom_sheet_defaults_m3.g.dart:34) times ease of the route's value (lines
// 1264-1270; flutter 3.47.9: widgets/routes.dart:1869).
//
// The expected numbers of the curves were computed outside of this project's code by the
// framework's rule for a Cubic (tst_bottomsheetmotion.cpp). The scene is a phone's window,
// 360 x 640, white; the sheet's content is 200 high, so the sheet is 360 x 200.
class tst_BottomSheetAnimation : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void opening_data();
    void opening();
    void closing_data();
    void closing();
    void backUpAfterADrag();
    void closesLinearlyAfterADrag();
    void closingAfterASplit();
    void openedWhileClosing();
    void dragWhileOpening();
    void releasedByItsVelocity_data();
    void releasedByItsVelocity();
    void dismissForAssistiveTechnology();
};

static QByteArray scene(const QByteArray &properties = {})
{
    return "Item { id: root; width: 360; height: 640\n"
           "function openSheet() { sheet.open() }\n"
           "function closeSheet() { sheet.close() }\n"
           "BottomSheet { id: sheet; objectName: \"sheet\"\n"
           "Theme.platform: Theme.MacOS; Theme.brightness: Theme.Light\n"
            + properties
            + "Item { width: 360; implicitHeight: 200 } } }";
}

static QObject *sheetOf(const SteppedScene &scene)
{
    return scene.find<QObject>(QStringLiteral("sheet"));
}

static QQuickItem *part(QObject *sheet, const char *name)
{
    return sheet->property(name).value<QQuickItem *>();
}

static qreal topOf(QObject *sheet)
{
    return part(sheet, "background")->mapToScene(QPointF(0, 0)).y();
}

static void call(const SteppedScene &scene, const char *function)
{
    QVERIFY(QMetaObject::invokeMethod(scene.root(), function));
}

// The red of a pixel of the scrim (#000000 in the light baseline scheme) over the white
// window with the scrim's opacity 0.32 times the given share
static qreal scrimRed(qreal share)
{
    return 255.0 * (1.0 - 0.32 * share);
}

static constexpr qreal computedTolerance = 1e-6;

// Opens the sheet and lets it open fully
static void openFully(SteppedScene &scene)
{
    call(scene, "openSheet");
    scene.step(0);
    scene.step(BottomSheetMotion::enterDuration);
}

// A slow drag with the mouse on the sheet's surface from y by dy, in steps of 2 px every
// 100 ms of the events' clock (about 20 px/s), and the release
static void slowDrag(QWindow *window, int y, int dy)
{
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, y));
    for (int moved = 2; moved <= dy; moved += 2)
        QTest::mouseMove(window, QPoint(180, y + moved), 100);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, y + dy), 100);
}

void tst_BottomSheetAnimation::initTestCase()
{
    // Qt Quick gives an item its role and its name only while accessibility is in use
    QAccessible::setActive(true);
}

void tst_BottomSheetAnimation::opening_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("value");
    QTest::addColumn<qreal>("share");
    // legacyDecelerate of t / 250, ease of t / 250
    QTest::newRow("25") << 25 << 0.305466652 << 0.095393139;
    QTest::newRow("100") << 100 << 0.755372480 << 0.681516769;
    QTest::newRow("200") << 200 << 0.977711504 << 0.975834042;
    QTest::newRow("250") << 250 << 1.0 << 1.0;
}

void tst_BottomSheetAnimation::opening()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, value);
    QFETCH(qreal, share);

    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    call(scene, "openSheet");
    scene.step(0);
    QCOMPARE(topOf(sheet), 640.0);
    scene.step(milliseconds);
    QVERIFY2(qAbs(topOf(sheet) - (640.0 - 200.0 * value)) < computedTolerance,
             qPrintable(QString::number(topOf(sheet))));
    QCOMPARE(sheet->property("opened").toBool(), milliseconds >= 250);
    const QImage image = scene.grab();
    QVERIFY(qAbs(SteppedScene::colorAt(image, 10, 10).red() - scrimRed(share)) <= 1.0);
}

void tst_BottomSheetAnimation::closing_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("value");
    QTest::addColumn<qreal>("share");
    // legacyDecelerate of 1 - t / 200, the curve run backwards in time; ease of the same
    QTest::newRow("50") << 50 << 0.964409471 << 0.960549487;
    QTest::newRow("100") << 100 << 0.839332700 << 0.801992255;
    QTest::newRow("150") << 150 << 0.578808263 << 0.409494728;
}

void tst_BottomSheetAnimation::closing()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, value);
    QFETCH(qreal, share);

    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    call(scene, "closeSheet");
    scene.step(0);
    scene.step(milliseconds);
    QVERIFY2(qAbs(topOf(sheet) - (640.0 - 200.0 * value)) < computedTolerance,
             qPrintable(QString::number(topOf(sheet))));
    const QImage image = scene.grab();
    QVERIFY(qAbs(SteppedScene::colorAt(image, 10, 10).red() - scrimRed(share)) <= 1.0);
    scene.step(200 - milliseconds);
    QCOMPARE(sheet->property("visible").toBool(), false);
}

// A drag of 40 down leaves the value at 0.8; the sheet goes back up in 50 ms (the share of
// 250 ms that is left) along Split(0.8, endCurve: legacyDecelerate): at 25 ms the value is
// 0.9, curved 0.8 + 0.2 x legacyDecelerate(0.5) = 0.967866540. The scrim follows the
// route's value while dragged: ease(0.8).
void tst_BottomSheetAnimation::backUpAfterADrag()
{
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    QWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 500));
    // the move that starts the drag is not counted
    QTest::mouseMove(window, QPoint(180, 502), 100);
    for (int y = 504; y <= 542; y += 2)
        QTest::mouseMove(window, QPoint(180, y), 100);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY2(qAbs(topOf(sheet) - 480.0) < computedTolerance,
             qPrintable(QString::number(topOf(sheet))));
    const QImage dragged = scene.grab();
    QVERIFY(qAbs(SteppedScene::colorAt(dragged, 10, 10).red()
                 - scrimRed(BottomSheetMotion::barrierShare(0.8)))
            <= 1.0);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 542), 100);
    scene.step(0);
    scene.step(25);
    QVERIFY2(qAbs(topOf(sheet) - (640.0 - 200.0 * 0.967866540)) < computedTolerance,
             qPrintable(QString::number(topOf(sheet))));
    scene.step(25);
    QCOMPARE(topOf(sheet), 440.0);
    QVERIFY(sheet->property("opened").toBool());
}

// A drag of 120 down leaves the value at 0.4, below half: the sheet closes, linearly, in
// 80 ms (the share of 200 ms that is left)
void tst_BottomSheetAnimation::closesLinearlyAfterADrag()
{
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    // 2 px for the start, then 120
    slowDrag(scene.root()->window(), 500, 122);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(topOf(sheet), 560.0);
    scene.step(40);
    QVERIFY2(qAbs(topOf(sheet) - (640.0 - 200.0 * 0.2)) < computedTolerance,
             qPrintable(QString::number(topOf(sheet))));
    scene.step(40);
    QCOMPARE(sheet->property("visible").toBool(), false);
}

// After a drag that went back up, a closing bends the value by the same Split(0.8): at
// 100 ms the value is 0.5, below the split and so linear; at 20 ms it is 0.9, curved
// 0.967866540
void tst_BottomSheetAnimation::closingAfterASplit()
{
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    slowDrag(scene.root()->window(), 500, 42);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(50);
    QCOMPARE(topOf(sheet), 440.0);
    call(scene, "closeSheet");
    scene.step(0);
    scene.step(20);
    QVERIFY2(qAbs(topOf(sheet) - (640.0 - 200.0 * 0.967866540)) < computedTolerance,
             qPrintable(QString::number(topOf(sheet))));
    scene.step(80);
    QVERIFY2(qAbs(topOf(sheet) - (640.0 - 200.0 * 0.5)) < computedTolerance,
             qPrintable(QString::number(topOf(sheet))));
}

// Opened again while it closes, the sheet goes back up from where it is and stays open
void tst_BottomSheetAnimation::openedWhileClosing()
{
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    const QSignalSpy closed(sheet, SIGNAL(closed()));
    const QSignalSpy opened(sheet, SIGNAL(opened()));
    const auto topAt = [](qreal progress) {
        return 640.0 - 200.0 * BottomSheetMotion::value(progress, 0.0);
    };
    const auto isAt = [&](qreal top) { return qAbs(topOf(sheet) - top) < computedTolerance; };
    call(scene, "closeSheet");
    scene.step(0);
    scene.step(150);
    QVERIFY2(isAt(topAt(0.25)), qPrintable(QString::number(topOf(sheet))));

    call(scene, "openSheet");
    scene.step(0);
    QVERIFY2(isAt(topAt(0.25)), qPrintable(QString::number(topOf(sheet))));
    const int way = BottomSheetMotion::forwardDuration(0.25);
    scene.step(60);
    QVERIFY2(isAt(topAt(0.25 + 0.75 * 60 / way)), qPrintable(QString::number(topOf(sheet))));
    scene.step(BottomSheetMotion::enterDuration - 60);
    QCOMPARE(topOf(sheet), 440.0);
    QCOMPARE(sheet->property("opened").toBool(), true);
    QCOMPARE(opened.size(), 1);
    scene.step(BottomSheetMotion::exitDuration);
    QCOMPARE(sheet->property("opened").toBool(), true);
    QCOMPARE(closed.size(), 0);

    // and it closes as before
    call(scene, "closeSheet");
    scene.step(0);
    scene.step(50);
    QVERIFY2(isAt(topAt(0.75)), qPrintable(QString::number(topOf(sheet))));
    scene.step(150);
    QCOMPARE(sheet->property("visible").toBool(), false);
    QCOMPARE(closed.size(), 1);
}

// A drag while the sheet opens stops the controller and the sheet follows the route's
// value itself (bottom_sheet.dart:314, 764-773; flutter 3.47.9:
// animation/animation_controller.dart:381-386): at 100 ms the value is 0.4; 10 down make
// it 0.35, linear
void tst_BottomSheetAnimation::dragWhileOpening()
{
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    call(scene, "openSheet");
    scene.step(0);
    scene.step(100);
    QWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 600));
    QTest::mouseMove(window, QPoint(180, 602), 100);
    QTest::mouseMove(window, QPoint(180, 612), 100);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY2(qAbs(topOf(sheet) - (640.0 - 200.0 * 0.35)) < computedTolerance,
             qPrintable(QString::number(topOf(sheet))));
    scene.step(100);
    QVERIFY2(qAbs(topOf(sheet) - (640.0 - 200.0 * 0.35)) < computedTolerance,
             qPrintable(QString::number(topOf(sheet))));
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, 612), 100);
    scene.step(0);
    scene.step(BottomSheetMotion::exitDuration);
    QCOMPARE(sheet->property("visible").toBool(), false);
}

void tst_BottomSheetAnimation::releasedByItsVelocity_data()
{
    // the way of the pointer in each step of 10 ms, of which the first begins the drag and
    // is not counted; the wait before the lift; how far the sheet is down then, of its 200
    QTest::addColumn<QList<int>>("steps");
    QTest::addColumn<int>("rest");
    QTest::addColumn<qreal>("moved");
    QTest::addColumn<bool>("closes");
    // 800 a second: above the half, and faster than 700
    QTest::newRow("800 a second downwards") << QList<int> { 8, 8, 8, 8, 8, 8, 8, 8, 8, 8 } << 0
                                            << 72.0 << true;
    // faster and faster, 700 a second in the last step and more at the lift by the fit
    QTest::newRow("faster and faster downwards") << QList<int> { 2, 2, 3, 4, 5, 6, 7 } << 0
                                                 << 27.0 << true;
    // 600 a second: the place decides, above the half
    QTest::newRow("600 a second downwards") << QList<int> { 6, 6, 6, 6, 6, 6, 6, 6, 6, 6 } << 0
                                            << 54.0 << false;
    // back up at 1000 a second: the place decides, above the half
    QTest::newRow("upwards, above the half")
            << QList<int> { 30, 30, 30, -10, -10 } << 0 << 40.0 << false;
    // below the half, also when it was thrown upwards
    QTest::newRow("upwards, below the half")
            << QList<int> { 40, 50, 40, 40, -10, -10 } << 0 << 110.0 << true;
    // 1500 a second and a rest of 60 ms: no velocity (flutter:
    // gestures/velocity_tracker.dart:173-180), above the half
    QTest::newRow("a rest before the lift") << QList<int> { 15, 15, 15, 15 } << 60 << 45.0
                                            << false;
}

// The end of a drag closes the sheet when the pointer went down faster than 700 a second,
// otherwise the place decides (bottom_sheet.dart:330-345). The velocity is that of the
// source's tracker, a fit over the last events (gesture/pointervelocity.h,
// ReleaseVelocity.Flutter), not Qt's estimate, which is 0.7 of the last step's.
void tst_BottomSheetAnimation::releasedByItsVelocity()
{
    QFETCH(QList<int>, steps);
    QFETCH(int, rest);
    QFETCH(qreal, moved);
    QFETCH(bool, closes);
    SteppedScene scene(::scene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    QWindow *window = scene.root()->window();
    int y = 500;
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, y));
    for (int step : steps)
        QTest::mouseMove(window, QPoint(180, y += step), 10);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QCOMPARE(topOf(sheet), 440.0 + moved);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(180, y), rest);
    scene.step(0);
    scene.step(BottomSheetMotion::enterDuration);
    QCOMPARE(sheet->property("visible").toBool(), !closes);
    if (!closes)
        QCOMPARE(topOf(sheet), 440.0);
}

// The drag handle is a button named "Dismiss" whose press action closes the sheet
// (bottom_sheet.dart:487-494, material_localizations.dart:1239)
void tst_BottomSheetAnimation::dismissForAssistiveTechnology()
{
    SteppedScene scene(::scene("showDragHandle: true\n"));
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    openFully(scene);
    QQuickItem *handle = part(sheet, "dragHandleItem");
    QVERIFY(handle);
    QAccessibleInterface *button = QAccessible::queryAccessibleInterface(handle->parentItem());
    QVERIFY(button);
    QCOMPARE(button->role(), QAccessible::Button);
    QCOMPARE(button->text(QAccessible::Name), QStringLiteral("Dismiss"));
    QVERIFY(button->actionInterface());
    QVERIFY(button->actionInterface()->actionNames().contains(
            QAccessibleActionInterface::pressAction()));
    button->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    scene.step(0);
    scene.step(BottomSheetMotion::exitDuration);
    QCOMPARE(sheet->property("visible").toBool(), false);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_BottomSheetAnimation>(argc, argv);
}

#include "tst_bottomsheetanimation.moc"
