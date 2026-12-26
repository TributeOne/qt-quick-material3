// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "viewinsets/viewinsets.h"

#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickWindow>

#include <cmath>

using Material3::ViewInsets;

// The style's Dialog while an on-screen keyboard covers the lower part of the window, on
// the test's own clock (ink/steppedscene.h). Qt reports no on-screen keyboard with the
// platform plugin offscreen or on the desktop: the test assigns ViewInsets.bottom, as an
// app with a keyboard height of its own does.
//
// The source pads the dialog with the view insets plus insetPadding (dialog.dart:270-272)
// in an AnimatedPadding of insetAnimationDuration, 100 ms, along insetAnimationCurve,
// Curves.decelerate (dialog.dart:86-87, 328-331), which is 1 - (1 - t)^2 (flutter
// 3.47.9: animation/curves.dart:1266-1272, 1486). The dialog is centered in the room that
// is left (dialog_defaults_m3.g.dart:13, dialog.dart:298), and is not higher than it.
//
// The scene is the reference's: 360 x 320, where the dialog with a title and a content is
// 280 x 116 at (40, 102) (tst_dialogfade.cpp, tst_dialog.qml).
class tst_DialogKeyboard : public QObject
{
    Q_OBJECT

private slots:
    void keyboardShows_data();
    void keyboardShows();
    void keyboardHides_data();
    void keyboardHides();
    void opensOverTheKeyboard();
    void heightIsLimitedByTheRoom();
    void pressesFollowTheDialog();
    void ownPlaceIsKept();
    void insetOfEveryFrame_data();
    void insetOfEveryFrame();
};

static QByteArray dialogScene(const QByteArray &content = "Supporting text")
{
    return QByteArray("import QtQuick.Controls\n"
                      "Item { id: root; width: 360; height: 320\n"
                      "property bool driven: false\n"
                      "FrameAnimation { running: root.driven\n"
                      "onTriggered: ViewInsets.bottom = Math.min(100, ViewInsets.bottom + 10) }\n"
                      "function openDialog() { dialog.open() }\n"
                      "function centerInHolder() { dialog.anchors.centerIn = holder }\n"
                      "Item { id: holder; objectName: \"holder\"\n"
                      "x: 100; y: 150; width: 100; height: 80\n"
                      "AlertDialog { id: dialog; objectName: \"dialog\"\n"
                      "Theme.platform: Theme.MacOS\n"
                      "title: \"Title\"; content: \"")
            + content + "\"\n} } }";
}

static ViewInsets *insetsOf(const SteppedScene &scene)
{
    return qmlEngine(scene.root())->singletonInstance<ViewInsets *>("Material3", "ViewInsets");
}

static QObject *dialogOf(const SteppedScene &scene)
{
    return scene.find<QObject>(QStringLiteral("dialog"));
}

// The surface of the dialog in the window
static QRectF boxOf(QObject *dialog)
{
    auto *background = dialog->property("background").value<QQuickItem *>();
    if (!background)
        return {};
    return background->mapRectToScene(QRectF(0, 0, background->width(), background->height()));
}

static void openDialog(SteppedScene &scene)
{
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "openDialog"));
    scene.step(0);
    scene.step(150);
    QVERIFY(dialogOf(scene)->property("opened").toBool());
}

// flutter 3.47.9: animation/curves.dart:1266-1272
static qreal decelerate(qreal t)
{
    return 1.0 - (1.0 - t) * (1.0 - t);
}

// Qt's OutQuad is the same parabola; the animation's steps are a few 1e-6 off
static constexpr qreal placeTolerance = 0.01;

static constexpr qreal keyboard = 100;
static constexpr qreal dialogHeight = 116;

// The upper edge of the dialog centered in the room above an inset
static qreal centeredTop(qreal inset)
{
    return (320 - inset - dialogHeight) / 2;
}

void tst_DialogKeyboard::keyboardShows_data()
{
    QTest::addColumn<int>("milliseconds");

    QTest::newRow("0") << 0;
    QTest::newRow("25") << 25;
    QTest::newRow("50") << 50;
    QTest::newRow("75") << 75;
    QTest::newRow("100") << 100;
}

// The dialog moves up into the middle of the room above the keyboard within 100 ms
void tst_DialogKeyboard::keyboardShows()
{
    QFETCH(int, milliseconds);

    SteppedScene scene(dialogScene());
    QVERIFY(scene.isValid());
    openDialog(scene);
    QObject *dialog = dialogOf(scene);
    QCOMPARE(boxOf(dialog), QRectF(40, 102, 280, dialogHeight));

    insetsOf(scene)->setBottom(keyboard);
    scene.step(0);
    scene.step(milliseconds);

    const QRectF box = boxOf(dialog);
    const qreal expected = centeredTop(keyboard * decelerate(milliseconds / 100.0));
    QVERIFY2(std::abs(box.y() - expected) < placeTolerance,
             qPrintable(QStringLiteral("%1, expected %2").arg(box.y()).arg(expected)));
    QCOMPARE(box.x(), 40.0);
    QCOMPARE(box.width(), 280.0);
    QCOMPARE(box.height(), dialogHeight);
}

void tst_DialogKeyboard::keyboardHides_data()
{
    QTest::addColumn<int>("milliseconds");

    QTest::newRow("0") << 0;
    QTest::newRow("40") << 40;
    QTest::newRow("100") << 100;
}

// And back down when the keyboard goes, along the same curve: the app's value is reset
// and the singleton follows Qt's report again
void tst_DialogKeyboard::keyboardHides()
{
    QFETCH(int, milliseconds);

    SteppedScene scene(dialogScene());
    QVERIFY(scene.isValid());
    ViewInsets *insets = insetsOf(scene);
    insets->setBottom(keyboard);
    openDialog(scene);
    QObject *dialog = dialogOf(scene);
    QCOMPARE(boxOf(dialog).y(), centeredTop(keyboard));

    // back to the keyboard Qt reports, which is none here
    insets->resetBottom();
    QCOMPARE(insets->bottom(), 0.0);
    scene.step(0);
    scene.step(milliseconds);

    const qreal expected = centeredTop(keyboard * (1.0 - decelerate(milliseconds / 100.0)));
    QVERIFY2(std::abs(boxOf(dialog).y() - expected) < placeTolerance,
             qPrintable(QStringLiteral("%1, expected %2").arg(boxOf(dialog).y()).arg(expected)));
}

// A dialog that opens while the keyboard is up stands above it from the start: the source's
// AnimatedPadding begins at the padding it is first given
void tst_DialogKeyboard::opensOverTheKeyboard()
{
    SteppedScene scene(dialogScene());
    QVERIFY(scene.isValid());
    insetsOf(scene)->setBottom(keyboard);
    scene.step(0);
    scene.step(100);
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "openDialog"));
    scene.step(0);
    QCOMPARE(boxOf(dialogOf(scene)).y(), centeredTop(keyboard));
}

// 24 above and below the room (dialog.dart:35, 270-272), and the content gets what is left
// (dialog.dart:935-941)
void tst_DialogKeyboard::heightIsLimitedByTheRoom()
{
    SteppedScene scene(dialogScene(
            "Line\\nLine\\nLine\\nLine\\nLine\\nLine\\nLine\\nLine\\nLine\\nLine\\nLine"));
    QVERIFY(scene.isValid());
    openDialog(scene);
    QObject *dialog = dialogOf(scene);
    QCOMPARE(boxOf(dialog), QRectF(40, 24, 280, 320 - 48));

    insetsOf(scene)->setBottom(keyboard);
    scene.step(0);
    scene.step(50);
    const qreal inset = keyboard * decelerate(0.5);
    QVERIFY2(std::abs(boxOf(dialog).height() - (320 - 48 - inset)) < placeTolerance,
             qPrintable(QString::number(boxOf(dialog).height())));
    QVERIFY2(std::abs(boxOf(dialog).y() - 24) < placeTolerance,
             qPrintable(QString::number(boxOf(dialog).y())));

    scene.step(50);
    QCOMPARE(boxOf(dialog), QRectF(40, 24, 280, 320 - 48 - keyboard));
}

// Presses go where the dialog is drawn: one on the raised surface stays in the dialog, one
// below it, where the surface was before the keyboard came, is beside it and closes it
// (barrierDismissible, dialog.dart:1626)
void tst_DialogKeyboard::pressesFollowTheDialog()
{
    SteppedScene scene(dialogScene());
    QVERIFY(scene.isValid());
    openDialog(scene);
    QObject *dialog = dialogOf(scene);
    insetsOf(scene)->setBottom(keyboard);
    scene.step(0);
    scene.step(100);
    const QRectF box = boxOf(dialog);
    QCOMPARE(box, QRectF(40, centeredTop(keyboard), 280, dialogHeight));

    QQuickWindow *window = scene.root()->window();
    // inside the raised surface and above where it was
    QTest::mouseClick(window, Qt::LeftButton, {}, QPoint(180, 60));
    scene.step(0);
    scene.step(150);
    QVERIFY(dialog->property("visible").toBool());

    // below the raised surface, inside where it was
    QTest::mouseClick(window, Qt::LeftButton, {}, QPoint(180, 200));
    scene.step(0);
    scene.step(150);
    QCOMPARE(dialog->property("visible").toBool(), false);
}

// A dialog that an app places itself is not moved: the source's dialog is only ever
// aligned in its padded room, and the keyboard shrinks the room from below
void tst_DialogKeyboard::ownPlaceIsKept()
{
    SteppedScene scene(dialogScene());
    QVERIFY(scene.isValid());
    QVERIFY(QMetaObject::invokeMethod(scene.root(), "centerInHolder"));
    openDialog(scene);
    QObject *dialog = dialogOf(scene);
    const QRectF before = boxOf(dialog);
    QCOMPARE(before, QRectF(100 + 50 - 140, 150 + 40 - 58, 280, dialogHeight));

    insetsOf(scene)->setBottom(keyboard);
    scene.step(0);
    scene.step(100);
    QCOMPARE(boxOf(dialog), before);
}

void tst_DialogKeyboard::insetOfEveryFrame_data()
{
    QTest::addColumn<bool>("byAnimation");

    QTest::newRow("from outside") << false;
    QTest::newRow("by an animation of the scene") << true;
}

// An inset that is given anew in every frame, as an app gives it that follows the keyboard
// frame by frame: the source's AnimatedPadding begins its 100 ms anew with every value, from
// where it is (flutter 3.47.9: widgets/implicit_animations.dart, didUpdateWidget), and so
// follows it a few frames behind. It does not stand still until the values end, whoever
// gives them.
void tst_DialogKeyboard::insetOfEveryFrame()
{
    QFETCH(bool, byAnimation);

    SteppedScene scene(dialogScene());
    QVERIFY(scene.isValid());
    openDialog(scene);
    QObject *dialog = dialogOf(scene);
    ViewInsets *insets = insetsOf(scene);
    if (byAnimation) {
        QVERIFY(scene.root()->setProperty("driven", true));
        scene.step(0);
    }

    // What the dialog follows with: a frame is 16 ms of the 100 from where it was. A value
    // given while the frame's animations run has its first step in the next frame.
    qreal followed = 0;
    qreal before = 0;
    for (int frame = 1; frame <= 10; ++frame) {
        if (!byAnimation)
            insets->setBottom(10 * frame);
        scene.step(16);
        before = followed;
        followed += (insets->bottom() - followed) * decelerate(0.16);
        const qreal least = byAnimation ? before - 10 * decelerate(0.16) : followed - 0.5;
        const qreal inset = 320 - dialogHeight - 2 * boxOf(dialog).y();
        QVERIFY2(inset >= least && inset <= insets->bottom(),
                 qPrintable(QStringLiteral("frame %1: follows with %2, at least %3 of %4")
                                    .arg(frame).arg(inset).arg(least).arg(insets->bottom())));
    }
    QCOMPARE(insets->bottom(), 100.0);
    scene.root()->setProperty("driven", false);
    scene.step(0);
    scene.step(100);
    QVERIFY(std::abs(boxOf(dialog).y() - centeredTop(100)) < placeTolerance);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_DialogKeyboard>(argc, argv);
}

#include "tst_dialogkeyboard.moc"
