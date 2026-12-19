// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "sidesheet/sidesheetmotion.h"

#include <QtGui/QAccessible>
#include <QtTest/QSignalSpy>

using Material3::SideSheetMotion;

// The style's SideSheet at moments of its motion, on the test's own clock
// (ink/steppedscene.h): the place of its surface, which is its background, the coplanar
// margin and the pixels of the modal sheet's scrim. And what assistive technology is told.
//
// The origins (docs/decisions/0025; SS is mdc-android:
// lib/java/com/google/android/material/sidesheet, VDH androidx customview 1.2.0:
// androidx/customview/widget/ViewDragHelper.java):
// - the modal sheet slides its whole way in and out in 275 ms along the emphasized curve
//   (SS/res/anim/m3_side_sheet_enter_from_right.xml:18-23, m3_side_sheet_exit_to_right.xml:
//   18-23), over the scrim at 32 % (mdc-android:
//   lib/java/com/google/android/material/dialog/res/values/tokens.xml:34), whose share is
//   the progress here (neither origin gives the fade)
// - the standard sheet slides as the drag helper slides without a velocity: (distance / way +
//   1) x 256 ms, at most 600, along t -= 1; t^5 + 1 (VDH:341-346, 591-603, 748-768;
//   SS/SideSheetBehavior.java:765-772)
// - after a slow release, whose velocity the drag helper takes as 0 (VDH:1558-1563), it goes
//   back the same way
//
// The expected values of the curves were computed outside of this project's code: the
// emphasized curve by the framework's rule (motion/tst_curves.cpp), the quintic one by hand.
// The scene is a phone's window, 360 x 640, white; the sheet is 256 wide.
class tst_SideSheetAnimation : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void modalOpening_data();
    void modalOpening();
    void modalClosing_data();
    void modalClosing();
    void standardOpening();
    void standardClosing();
    void backAfterASlowRelease();
    void modalAccessible();
    void standardAccessible();
};

static QByteArray modalScene()
{
    return "Item { id: root; width: 360; height: 640\n"
           "function openSheet() { sheet.open() }\n"
           "function closeSheet() { sheet.close() }\n"
           "SideSheet { id: sheet; objectName: \"sheet\"; modal: true; headline: \"Filters\"\n"
           "Theme.platform: Theme.MacOS; Theme.brightness: Theme.Light } }";
}

static QByteArray standardScene()
{
    return "Item { id: root; width: 360; height: 640\n"
           "function openSheet() { sheet.open() }\n"
           "function closeSheet() { sheet.close() }\n"
           "SideSheet { id: sheet; objectName: \"sheet\"; coplanar: true; headline: \"Filters\"\n"
           "Theme.platform: Theme.MacOS; Theme.brightness: Theme.Light } }";
}

static QObject *sheetOf(const SteppedScene &scene)
{
    return scene.find<QObject>(QStringLiteral("sheet"));
}

static QQuickItem *part(QObject *sheet, const char *name)
{
    return sheet->property(name).value<QQuickItem *>();
}

static qreal leftOf(QObject *sheet)
{
    return part(sheet, "background")->mapToScene(QPointF(0, 0)).x();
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

static bool isAt(QObject *sheet, qreal left, qreal tolerance = computedTolerance)
{
    return qAbs(leftOf(sheet) - left) < tolerance;
}

// The modal sheet is drawn at its place by a translation of the popup's item, which Qt keeps
// in a matrix of floats: its place is that close
static constexpr qreal translationTolerance = 1e-4;

void tst_SideSheetAnimation::initTestCase()
{
    // Qt Quick gives an item its role and its name only while accessibility is in use
    QAccessible::setActive(true);
}

void tst_SideSheetAnimation::modalOpening_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("value");
    // the emphasized curve at t / 275
    QTest::newRow("25") << 25 << 0.075226545;
    QTest::newRow("100") << 100 << 0.891616211;
    QTest::newRow("200") << 200 << 0.989455861;
    QTest::newRow("275") << 275 << 1.0;
}

void tst_SideSheetAnimation::modalOpening()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, value);

    SteppedScene scene(modalScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    call(scene, "openSheet");
    scene.step(0);
    QVERIFY2(isAt(sheet, 360.0), qPrintable(QString::number(leftOf(sheet))));
    scene.step(milliseconds);
    QVERIFY2(isAt(sheet, 360.0 - 256.0 * value, translationTolerance),
             qPrintable(QString::number(leftOf(sheet))));
    QVERIFY(qAbs(sheet->property("progress").toReal() - value) < computedTolerance);
    QObject *popup = sheet->property("popup").value<QObject *>();
    QCOMPARE(popup->property("opened").toBool(), milliseconds >= 275);
    const QImage image = scene.grab();
    QVERIFY(qAbs(SteppedScene::colorAt(image, 10, 320).red() - scrimRed(value)) <= 1.0);
}

void tst_SideSheetAnimation::modalClosing_data()
{
    QTest::addColumn<int>("milliseconds");
    QTest::addColumn<qreal>("value");
    // the emphasized curve at t / 275, the way out
    QTest::newRow("50") << 50 << 0.529277725;
    QTest::newRow("150") << 150 << 0.962223680;
}

void tst_SideSheetAnimation::modalClosing()
{
    QFETCH(int, milliseconds);
    QFETCH(qreal, value);

    SteppedScene scene(modalScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    QSignalSpy closed(sheet, SIGNAL(closed()));
    call(scene, "openSheet");
    scene.step(0);
    scene.step(SideSheetMotion::modalDuration);
    call(scene, "closeSheet");
    scene.step(0);
    scene.step(milliseconds);
    QVERIFY2(isAt(sheet, 104.0 + 256.0 * value, translationTolerance),
             qPrintable(QString::number(leftOf(sheet))));
    const QImage image = scene.grab();
    QVERIFY(qAbs(SteppedScene::colorAt(image, 10, 320).red() - scrimRed(1.0 - value)) <= 1.0);
    scene.step(SideSheetMotion::modalDuration - milliseconds);
    QCOMPARE(sheet->property("popup").value<QObject *>()->property("visible").toBool(), false);
    QCOMPARE(closed.size(), 1);
}

// open() slides the whole way of 256 in (256 / 256 + 1) x 256 = 512 ms along the quintic
// curve; the coplanar margin follows the sheet
void tst_SideSheetAnimation::standardOpening()
{
    SteppedScene scene(standardScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    QSignalSpy opened(sheet, SIGNAL(opened()));
    call(scene, "openSheet");
    scene.step(0);
    QVERIFY2(isAt(sheet, 360.0), qPrintable(QString::number(leftOf(sheet))));
    QCOMPARE(sheet->property("sheetState").toInt(), 3); // Settling
    scene.step(100);
    QVERIFY2(isAt(sheet, 360.0 - 256.0 * 0.662606839), qPrintable(QString::number(leftOf(sheet))));
    QVERIFY(qAbs(sheet->property("coplanarMargin").toReal() - 256.0 * 0.662606839)
            < computedTolerance);
    scene.step(156);
    QVERIFY2(isAt(sheet, 360.0 - 256.0 * 0.96875), qPrintable(QString::number(leftOf(sheet))));
    QCOMPARE(opened.size(), 0);
    scene.step(256);
    QCOMPARE(leftOf(sheet), 104.0);
    QCOMPARE(sheet->property("sheetState").toInt(), 1); // Expanded
    QCOMPARE(opened.size(), 1);
}

void tst_SideSheetAnimation::standardClosing()
{
    SteppedScene scene(standardScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    QSignalSpy closed(sheet, SIGNAL(closed()));
    call(scene, "openSheet");
    scene.step(0);
    scene.step(512);
    call(scene, "closeSheet");
    scene.step(0);
    scene.step(100);
    QVERIFY2(isAt(sheet, 104.0 + 256.0 * 0.662606839), qPrintable(QString::number(leftOf(sheet))));
    scene.step(412);
    QCOMPARE(leftOf(sheet), 360.0);
    QCOMPARE(sheet->property("sheetState").toInt(), 0); // Hidden
    QCOMPARE(closed.size(), 1);
    QCOMPARE(part(sheet, "background")->isVisible(), false);
}

// A slow drag of 64 toward the edge, after the 10 that begin it, leaves the progress 0.75;
// released slowly the velocity is 0, the sheet goes back in (64 / 256 + 1) x 256 = 320 ms
void tst_SideSheetAnimation::backAfterASlowRelease()
{
    SteppedScene scene(standardScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    call(scene, "openSheet");
    scene.step(0);
    scene.step(512);
    QWindow *window = scene.root()->window();
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, QPoint(200, 320));
    QTest::mouseMove(window, QPoint(210, 320), 100);
    for (int x = 212; x <= 274; x += 2)
        QTest::mouseMove(window, QPoint(x, 320), 100);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    QVERIFY2(isAt(sheet, 104.0 + 64.0), qPrintable(QString::number(leftOf(sheet))));
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, QPoint(274, 320), 100);
    scene.step(0);
    scene.step(100);
    QVERIFY2(isAt(sheet, 360.0 - 256.0 * 0.961602449), qPrintable(QString::number(leftOf(sheet))));
    scene.step(220);
    QCOMPARE(leftOf(sheet), 104.0);
    QCOMPARE(sheet->property("sheetState").toInt(), 1); // Expanded
}

// The site: the role Dialog, the headline as the name, a close button named "Close"
// (m3.material.io/components/side-sheets/accessibility, read 2026-12-19)
void tst_SideSheetAnimation::modalAccessible()
{
    SteppedScene scene(modalScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    call(scene, "openSheet");
    scene.step(0);
    scene.step(SideSheetMotion::modalDuration);
    QQuickItem *popupItem = part(sheet, "background")->parentItem()->parentItem()->parentItem();
    QAccessibleInterface *dialog = QAccessible::queryAccessibleInterface(popupItem);
    QVERIFY(dialog);
    QCOMPARE(dialog->role(), QAccessible::Dialog);
    QCOMPARE(dialog->text(QAccessible::Name), QStringLiteral("Filters"));
    QAccessibleInterface *close =
            QAccessible::queryAccessibleInterface(part(sheet, "closeButtonItem"));
    QVERIFY(close);
    QCOMPARE(close->role(), QAccessible::Button);
    QCOMPARE(close->text(QAccessible::Name), QStringLiteral("Close"));
}

void tst_SideSheetAnimation::standardAccessible()
{
    SteppedScene scene(standardScene());
    QVERIFY(scene.isValid());
    QObject *sheet = sheetOf(scene);
    call(scene, "openSheet");
    scene.step(0);
    scene.step(512);
    QAccessibleInterface *surface =
            QAccessible::queryAccessibleInterface(part(sheet, "background")->parentItem());
    QVERIFY(surface);
    QCOMPARE(surface->role(), QAccessible::Dialog);
    QCOMPARE(surface->text(QAccessible::Name), QStringLiteral("Filters"));
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_SideSheetAnimation>(argc, argv);
}

#include "tst_sidesheetanimation.moc"
