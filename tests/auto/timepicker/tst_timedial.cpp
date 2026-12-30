// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "motion/easings.h"
#include "spring/springs.h"
#include "spring/springsimulation.h"
#include "textfield/composedtext.h"
#include "timepicker/timedial.h"
#include "timepicker/timepickermodel.h"

#include <QtGui/QMouseEvent>
#include <QtGui/QPointingDevice>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtCore/QPointer>
#include <QtCore/QRegularExpression>

#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>

using Material3::ComposedText;
using Material3::SpringDescription;
using Material3::Springs;
using Material3::SpringSimulation;
using Material3::TimeDial;
using Material3::TimeOfDay;
using Material3::TimePickerModel;

// The dial of a TimePicker on the test's own clock (ink/steppedscene.h): what a tap, a drag, two
// fingers and a scroller around it do, and the way of the selector (time_picker.dart:1117-1396;
// test/time_picker_test.dart:361-522). Numbers named "measured" are those of a run of the original
// (material_ui 1.14.0, flutter 3.47.9) under the same input.
class tst_TimeDial : public QObject
{
    Q_OBJECT

private slots:
    void init();

    void tapOnAnHour();
    void tapBesideTheCircle();
    void tapOnAMinute_data();
    void tapOnAMinute();
    void tapOnWhatIsChosen();
    void rings_data();
    void rings();
    void turning();
    void turningToTheOtherRing();
    void turningTheShorterWay();
    void ringAtOnce();
    void hidden();
    void selectorAtRest();

    void springTurning_data();
    void springTurning();
    void springTheShorterWay_data();
    void springTheShorterWay();
    void springTurnsRoundFromRest();
    void springToTheSamePlaceGoesOn();
    void springEndsAfterMaterial3();
    void springHidden();
    void springUnderAFinger();
    void springOfATap();
    void numbersFade_data();
    void numbersFade();
    void numbersFadeBack();
    void numbersAtOnce();
    void leavingNumbersOfAnotherLanguage();
    void corners_data();
    void corners();
    void cornersOfAPressThatSelects();
    void cornersTurnRoundFromRest();
    void noSpringOfMaterial3();

    void dragOverTheHours();
    void dragOverTheMinutes();
    void dragGoesToItsNumber();
    void dragToTheOtherRing();
    void dragBeginsAfterAWay();
    void mouseDragBeginsAtOnce();
    void canceledDrag();

    void besideAScroller_data();
    void besideAScroller();
    void oneLongStepInAScroller_data();
    void oneLongStepInAScroller();
    void nothingHeldInAScroller();
    void penInAScroller_data();
    void penInAScroller();
    void whereNothingScrolls();

    void secondFinger_data();
    void secondFinger();
    void bothFingersMove_data();
    void bothFingersMove();
    void twoRestingFingers();
    void dragAfterTheTapOfTheOther_data();
    void dragAfterTheTapOfTheOther();

    void resetFromTheHandler_data();
    void resetFromTheHandler();
    void resetUnderAFinger_data();
    void resetUnderAFinger();
    void otherModeFromTheHandler();
    void otherModeUnderAFinger();
    void formatFromTheHandler();
    void goneFromTheHandler_data();
    void goneFromTheHandler();
    void handlerOfTheText_data();
    void handlerOfTheText();
    void deletedByTheHandlerOfTheText();
    void formatUnderAFinger();
    void inkOfAPress_data();
    void inkOfAPress();
};

void tst_TimeDial::init()
{
    QTest::failOnWarning(QRegularExpression(
            QStringLiteral("TypeError|ReferenceError|Binding loop|Unable to|activeFocusOnTab")));
}

static QByteArray pickerQml(const QByteArray &time, const QByteArray &more = {})
{
    return "TimePicker { objectName: \"picker\"; width: 310; height: 420\n"
           "Theme.brightness: Theme.Light; Theme.platform: Theme.Android; landscape: false\n"
           "locale: Qt.locale(\"en_US\"); initialTime: ({ " + time + " })\n"
           "property string told: \"\"\n"
           "onTimeChanged: time => told += time.hour + \":\" + time.minute + \" \"\n"
           "function platformOf(name) { Theme.platform = name }\n"
           "function opacityOf(leaving, index) {\n"
           "const label = leaving ? dialItem.leavingNumberItem(index) : dialItem.numberItem(index)\n"
           "return label ? label.opacity : -1 }\n"
           + more + " }";
}

static QPointingDevice *touchDevice()
{
    static QPointingDevice *device = QTest::createTouchDevice();
    return device;
}

struct Picker
{
    explicit Picker(SteppedScene &scene)
        : scene(scene), window(scene.root()->window()),
          item(scene.find(QStringLiteral("picker"))),
          dial(item->property("dialItem").value<TimeDial *>()), model(dial->model())
    {
        scene.frame();
        scene.frame();
    }

    // A place on the dial by the angle of a clock in degrees and the distance from the middle
    QPoint at(double angle, double distance) const
    {
        const double radians = angle * M_PI / 180;
        return (dial->mapToScene(dial->middle())
                + QPointF(distance * std::sin(radians), -distance * std::cos(radians)))
                .toPoint();
    }
    // Where the selector is, by the angle of a clock
    double angle() const
    {
        const QPointF way = dial->selector() - dial->middle();
        const double degrees = std::atan2(way.x(), -way.y()) * 180 / M_PI;
        return degrees < -1e-6 ? degrees + 360 : degrees;
    }
    void tap(QPoint place) const
    {
        QTest::mouseClick(window, Qt::LeftButton, {}, place);
        QCoreApplication::processEvents();
    }
    // The box of the selector in the picker, as the original was measured
    QPointF box() const { return dial->mapToItem(item, dial->selector()) - QPointF(24, 24); }
    TimeOfDay time() const { return model->selectedTime(); }
    QString told() const { return item->property("told").toString().trimmed(); }

    SteppedScene &scene;
    QQuickWindow *window;
    QQuickItem *item;
    TimeDial *dial;
    TimePickerModel *model;
};

// Fingers on the dial, each by its number
struct Fingers
{
    explicit Fingers(const Picker &picker) : picker(picker) { }

    void press(int id, QPoint place)
    {
        at[id] = place;
        down[id] = true;
        send(id, 'p');
    }
    void lift(int id)
    {
        send(id, 'r');
        down[id] = false;
    }
    void moveTo(int id, QPoint place)
    {
        at[id] = place;
        send(id, 'm');
    }
    void moveBoth(QPoint first, QPoint second)
    {
        at[0] += first;
        at[1] += second;
        QTest::touchEvent(picker.window, touchDevice())
                .move(0, at[0], picker.window)
                .move(1, at[1], picker.window);
        settle();
    }
    void send(int id, char what)
    {
        {
            QTest::QTouchEventSequence event = QTest::touchEvent(picker.window, touchDevice());
            if (down[1 - id])
                event.stationary(1 - id);
            if (what == 'p')
                event.press(id, at[id], picker.window);
            else if (what == 'm')
                event.move(id, at[id], picker.window);
            else
                event.release(id, at[id], picker.window);
        }
        settle();
    }
    void settle() const
    {
        QCoreApplication::processEvents();
        picker.scene.frame();
    }

    const Picker &picker;
    QPoint at[2];
    bool down[2] = { false, false };
};

static double eased(double t)
{
    return Material3::Easings::legacy.transform(t);
}

// ------------------------------------------------------------------------------ taps

void tst_TimeDial::tapOnAnHour()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Hour));
    picker.tap(picker.at(90, 100));
    QCOMPARE(picker.time(), TimeOfDay(3, 15));
    QCOMPARE(picker.told(), QStringLiteral("3:15"));
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Minute));
    // in the half of the day that is chosen
    SteppedScene later(pickerQml("hour: 19, minute: 15"));
    const Picker pm(later);
    pm.tap(pm.at(90, 100));
    QCOMPARE(pm.time(), TimeOfDay(15, 15));
    // 12 is the first hour of it
    pm.model->setMode(TimePickerModel::Hour);
    pm.tap(pm.at(0, 100));
    QCOMPARE(pm.time(), TimeOfDay(12, 15));
}

// The whole area counts, which is higher than the circle here
void tst_TimeDial::tapBesideTheCircle()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    QCOMPARE(picker.dial->size(), QSizeF(256, 264));
    const QPointF corner = picker.dial->mapToScene(QPointF(253, 261));
    picker.tap(corner.toPoint());
    QCOMPARE(picker.time(), TimeOfDay(5, 15));
}

void tst_TimeDial::tapOnAMinute_data()
{
    QTest::addColumn<double>("angle");
    QTest::addColumn<int>("minute");
    // test/time_picker_test.dart:487-505 and around the borders
    QTest::newRow("0") << 0.0 << 0;
    QTest::newRow("on 15") << 90.0 << 15;
    QTest::newRow("22 is 20") << 132.0 << 20;
    QTest::newRow("23 is 25") << 138.0 << 25;
    QTest::newRow("57 is 55") << 342.0 << 55;
    QTest::newRow("58 is 0") << 348.0 << 0;
}

void tst_TimeDial::tapOnAMinute()
{
    QFETCH(double, angle);
    SteppedScene scene(pickerQml("hour: 7, minute: 33"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.model->setMode(TimePickerModel::Minute);
    picker.tap(picker.at(angle, 100));
    QTEST(picker.time().minute(), "minute");
    QCOMPARE(picker.time().hour(), 7);
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Minute));
}

void tst_TimeDial::tapOnWhatIsChosen()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.tap(picker.at(210, 100));
    QCOMPARE(picker.told(), QString());
    // it goes on to the minutes all the same (time_picker.dart:1382-1384)
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Minute));
    picker.tap(picker.at(90, 100));
    QCOMPARE(picker.told(), QString());
}

void tst_TimeDial::rings_data()
{
    QTest::addColumn<double>("angle");
    QTest::addColumn<int>("distance");
    QTest::addColumn<int>("hour");
    // half way between 72 and 100 is 86 (time_picker.dart:1322-1326, 1283-1285)
    QTest::newRow("outer") << 90.0 << 100 << 3;
    QTest::newRow("outer at the border") << 90.0 << 87 << 3;
    QTest::newRow("inner at the border") << 90.0 << 85 << 15;
    QTest::newRow("inner") << 90.0 << 72 << 15;
    QTest::newRow("near the middle") << 90.0 << 10 << 15;
    QTest::newRow("beyond the circle") << 90.0 << 127 << 3;
    QTest::newRow("0") << 0.0 << 100 << 0;
    QTest::newRow("12") << 0.0 << 72 << 12;
}

void tst_TimeDial::rings()
{
    QFETCH(double, angle);
    QFETCH(int, distance);
    SteppedScene scene(pickerQml("hour: 7, minute: 15", "alwaysUse24HourFormat: true"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.tap(picker.at(angle, distance));
    QTEST(picker.time().hour(), "hour");
}

// ------------------------------------------------------------------- the way of the selector

static bool isNear(QPointF a, QPointF b, double by)
{
    return std::abs(a.x() - b.x()) < by && std::abs(a.y() - b.y()) < by;
}

// The scene time_picker/turning: from 3 to 40 minutes. Measured.
void tst_TimeDial::turning()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 40"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    QVERIFY(isNear(picker.box(), QPointF(81, 350.603), 0.01));
    // a little beside the 3, on which the selector is at once (time_picker.dart:1327-1335)
    picker.tap(picker.at(82, 100));
    scene.step(0);
    QVERIFY(std::abs(picker.angle() - 90) < 0.01);
    const QPointF measured[] = { { 212.363, 322.138 }, { 86.635, 353.62 }, { 50.166, 322.872 } };
    for (const QPointF &box : measured) {
        scene.step(50);
        QVERIFY2(isNear(picker.box(), box, 0.01),
                 qPrintable(QStringLiteral("%1 %2").arg(picker.box().x()).arg(picker.box().y())));
    }
    scene.step(50);
    QVERIFY(std::abs(picker.angle() - 240) < 0.01);
    // and there it stays
    scene.step(500);
    QVERIFY(std::abs(picker.angle() - 240) < 0.01);
}

// The scene time_picker/turning_24: the other ring at once, for the minutes. Measured.
void tst_TimeDial::turningToTheOtherRing()
{
    SteppedScene scene(pickerQml("hour: 1, minute: 55", "alwaysUse24HourFormat: true"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.tap(picker.at(90, 72));
    QCOMPARE(picker.time(), TimeOfDay(15, 55));
    scene.step(0);
    QCOMPARE(picker.dial->selectorDistance(), 100.0);
    scene.step(100);
    QVERIFY2(isNear(picker.box(), QPointF(125.645, 156.143), 0.01),
             qPrintable(QStringLiteral("%1 %2").arg(picker.box().x()).arg(picker.box().y())));
}

// time_picker.dart:1207-1209, 1220-1224: over 12 and not back past 6
void tst_TimeDial::turningTheShorterWay()
{
    for (const bool back : { false, true }) {
        // over 3 o'clock, where the angle begins again
        SteppedScene scene(pickerQml(back ? "hour: 7, minute: 10" : "hour: 7, minute: 20"));
        QVERIFY(scene.isValid());
        const Picker picker(scene);
        picker.tap(picker.at(back ? 120 : 60, 100));
        scene.step(0);
        for (int i = 1; i <= 4; ++i) {
            scene.step(50);
            const double way = 60 * eased(i / 4.0);
            const double angle = back ? 120 - way : 60 + way;
            QVERIFY(std::abs(std::remainder(picker.angle() - angle, 360)) < 0.01);
        }
    }
}

// The ring has no way of its own (time_picker.dart:1238-1245)
void tst_TimeDial::ringAtOnce()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15", "alwaysUse24HourFormat: true"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    QCOMPARE(picker.dial->selectorDistance(), 100.0);
    picker.model->choose(TimeOfDay(16, 15));
    QCOMPARE(picker.dial->selectorDistance(), 72.0);
    QVERIFY(std::abs(picker.angle() - 210) < 0.01);
    scene.step(0);
    scene.step(200);
    QVERIFY(std::abs(picker.angle() - 120) < 0.01);
}

// Nobody sees it: it is there
void tst_TimeDial::hidden()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.item->setVisible(false);
    picker.model->choose(TimeOfDay(3, 15));
    QVERIFY(std::abs(picker.angle() - 90) < 0.01);
}

void tst_TimeDial::selectorAtRest()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 23"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    QVERIFY(!picker.dial->isBetweenNumbers());
    QCOMPARE(picker.dial->coveredNumber(), 7);
    picker.model->setMode(TimePickerModel::Minute);
    scene.step(0);
    scene.step(200);
    // between 20 and 25, nearer to that (time_picker.dart:1101-1108)
    QVERIFY(picker.dial->isBetweenNumbers());
    QCOMPARE(picker.dial->coveredNumber(), 5);
    QVERIFY(std::abs(std::remainder(picker.dial->handAngle() - (138 - 90), 360)) < 0.01);
}

// ------------------------------------------------------------------- Material 3 Expressive

static const QByteArray expressive = "Theme.styleVariant: Theme.Material3Expressive\n"
                                     "function plain() { Theme.styleVariant = Theme.Material3 }";
static const QByteArray standardMotion = expressive + "\nTheme.motionScheme: Theme.StandardMotion";

// How much of a way a spring has gone after a time from rest
static double gone(const SpringDescription &spring, int milliseconds)
{
    return SpringSimulation(spring, 0.0, 1.0, 0.0).x(milliseconds / 1000.0);
}

static bool isAngle(const Picker &picker, double angle)
{
    // the spring rests 0.001 radians before its end
    if (std::abs(std::remainder(picker.angle() - angle, 360)) < 0.08)
        return true;
    qWarning("the selector is at %f, not at %f", picker.angle(), angle);
    return false;
}

static void addSchemes()
{
    QTest::addColumn<bool>("standard");
    QTest::newRow("expressive") << false;
    QTest::newRow("standard") << true;
}

void tst_TimeDial::springTurning_data()
{
    addSchemes();
}

// The scene hour_to_minute of tools/compose_reference
void tst_TimeDial::springTurning()
{
    QFETCH(bool, standard);
    SteppedScene scene(pickerQml("hour: 1, minute: 25", standard ? standardMotion : expressive));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    const SpringDescription spring =
            standard ? Springs::standardDefaultSpatial : Springs::expressiveDefaultSpatial;
    picker.model->setMode(TimePickerModel::Minute);
    scene.step(0);
    QVERIFY(isAngle(picker, 30));
    for (int time = 40; time <= 400; time += 40) {
        scene.step(40);
        QVERIFY(isAngle(picker, 30 + 120 * gone(spring, time)));
    }
    scene.step(2000);
    QVERIFY(std::abs(picker.angle() - 150) < 0.001);
}

void tst_TimeDial::springTheShorterWay_data()
{
    QTest::addColumn<QByteArray>("time");
    QTest::addColumn<double>("from");
    QTest::addColumn<double>("way");
    QTest::newRow("over 12") << QByteArray("hour: 11, minute: 10") << 330.0 << 90.0;
    QTest::newRow("back over 12") << QByteArray("hour: 1, minute: 50") << 30.0 << -90.0;
    QTest::newRow("over 3") << QByteArray("hour: 2, minute: 20") << 60.0 << 60.0;
    // half a turn goes against the clock (compose material3: TimePicker.kt:1773-1788)
    QTest::newRow("half a turn") << QByteArray("hour: 12, minute: 30") << 0.0 << -180.0;
    QTest::newRow("half a turn from 4") << QByteArray("hour: 4, minute: 50") << 120.0 << -180.0;
}

void tst_TimeDial::springTheShorterWay()
{
    QFETCH(QByteArray, time);
    QFETCH(double, from);
    QFETCH(double, way);
    SteppedScene scene(pickerQml(time, expressive));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.model->setMode(TimePickerModel::Minute);
    scene.step(0);
    scene.step(60);
    QVERIFY(isAngle(picker, from + way * gone(Springs::expressiveDefaultSpatial, 60)));
    scene.step(2000);
    QVERIFY(isAngle(picker, from + way));
}

// compose material3: TimePicker.kt:1741-1753; what is cancelled leaves no velocity
void tst_TimeDial::springTurnsRoundFromRest()
{
    SteppedScene scene(pickerQml("hour: 1, minute: 25", expressive));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    const SpringDescription spring = Springs::expressiveDefaultSpatial;
    picker.model->setMode(TimePickerModel::Minute);
    scene.step(0);
    scene.step(60);
    const double turned = 30 + 120 * gone(spring, 60);
    picker.model->setMode(TimePickerModel::Hour);
    scene.step(0);
    QVERIFY(isAngle(picker, turned));
    for (int time = 20; time <= 100; time += 20) {
        scene.step(20);
        QVERIFY(isAngle(picker, turned + (30 - turned) * gone(spring, time)));
    }
}

// compose material3: TimePicker.kt:1755-1771
void tst_TimeDial::springToTheSamePlaceGoesOn()
{
    SteppedScene scene(pickerQml("hour: 1, minute: 25", expressive));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.model->setMode(TimePickerModel::Minute);
    scene.step(0);
    scene.step(60);
    // the numbers may be others, the place of the 25 is not
    picker.model->setAlwaysUse24HourFormat(true);
    scene.step(0);
    scene.step(60);
    QVERIFY(isAngle(picker, 30 + 120 * gone(Springs::expressiveDefaultSpatial, 120)));
}

void tst_TimeDial::springEndsAfterMaterial3()
{
    SteppedScene scene(pickerQml("hour: 1, minute: 25", expressive));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    const SpringDescription spring = Springs::expressiveDefaultSpatial;
    picker.model->setMode(TimePickerModel::Minute);
    scene.step(0);
    scene.step(40);
    QMetaObject::invokeMethod(picker.item, "plain");
    scene.step(40);
    const double turned = 30 + 120 * gone(spring, 80);
    QVERIFY(isAngle(picker, turned));
    // a change on the way bends it by the same spring
    picker.model->setMode(TimePickerModel::Hour);
    scene.step(0);
    scene.step(40);
    QVERIFY(isAngle(picker, turned + (30 - turned) * gone(spring, 40)));
    scene.step(2000);
    // and the next way is that of Material 3
    picker.model->setMode(TimePickerModel::Minute);
    scene.step(0);
    scene.step(50);
    QVERIFY(isAngle(picker, 30 + 120 * eased(0.25)));
    scene.step(150);
    QVERIFY(std::abs(picker.angle() - 150) < 0.01);
}

void tst_TimeDial::springHidden()
{
    SteppedScene scene(pickerQml("hour: 1, minute: 25", expressive));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.item->setVisible(false);
    picker.model->setMode(TimePickerModel::Minute);
    QVERIFY(std::abs(picker.angle() - 150) < 0.01);
    QCOMPARE(picker.dial->property("fading").toBool(), false);
}

// A finger takes the selector from the spring
void tst_TimeDial::springUnderAFinger()
{
    SteppedScene scene(pickerQml("hour: 1, minute: 25", expressive));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.model->setMode(TimePickerModel::Minute);
    scene.step(0);
    scene.step(40);
    picker.dial->dragTo(QPointF(picker.dial->middle() + QPointF(-100, 0)));
    QVERIFY(isAngle(picker, 270));
    scene.step(40);
    QVERIFY(isAngle(picker, 270));
}

// To a minute by the spring; an hour is there at once, and the way to the minutes begins there
// (compose material3: TimePicker.kt:1912-1937)
void tst_TimeDial::springOfATap()
{
    SteppedScene scene(pickerQml("hour: 1, minute: 5", expressive));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    const SpringDescription spring = Springs::expressiveDefaultSpatial;
    picker.tap(picker.at(90, 100));
    QCOMPARE(picker.time(), TimeOfDay(3, 5));
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Minute));
    scene.step(0);
    QVERIFY(isAngle(picker, 90));
    scene.step(40);
    QVERIFY(isAngle(picker, 90 - 60 * gone(spring, 40)));
    scene.step(2000);
    QVERIFY(isAngle(picker, 30));
    picker.tap(picker.at(120, 100));
    QCOMPARE(picker.time(), TimeOfDay(3, 20));
    scene.step(0);
    QVERIFY(isAngle(picker, 30));
    for (int time = 40; time <= 200; time += 40) {
        scene.step(40);
        QVERIFY(isAngle(picker, 30 + 90 * gone(spring, time)));
    }
    scene.step(2000);
    QVERIFY(std::abs(picker.angle() - 120) < 0.001);
}

// Of a number that is chosen from, or of one that goes; -1 for none
enum Which { Number, Leaving };
static double opacityOf(const Picker &picker, Which which, int index)
{
    QVariant opacity;
    if (!QMetaObject::invokeMethod(picker.item, "opacityOf", Q_RETURN_ARG(QVariant, opacity),
                                   Q_ARG(QVariant, which == Leaving), Q_ARG(QVariant, index)))
        return -2;
    return opacity.toDouble();
}

void tst_TimeDial::numbersFade_data()
{
    addSchemes();
}

// compose material3: TimePicker.kt:3293-3308
void tst_TimeDial::numbersFade()
{
    QFETCH(bool, standard);
    SteppedScene scene(pickerQml("hour: 1, minute: 25", (standard ? standardMotion : expressive)
                                                                + "\nalwaysUse24HourFormat: true"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    const SpringDescription spring =
            standard ? Springs::standardDefaultEffects : Springs::expressiveDefaultEffects;
    QCOMPARE(opacityOf(picker, Leaving, 0), -1.0);
    picker.model->setMode(TimePickerModel::Minute);
    scene.step(0);
    // the 24 hours in their two rings, while the twelve minutes come
    QCOMPARE(opacityOf(picker, Number, 11), 0.0);
    QCOMPARE(opacityOf(picker, Number, 12), -1.0);
    QCOMPARE(opacityOf(picker, Leaving, 23), 1.0);
    // the padding of the outer ring and the way to the inner one (time_picker.dart:51-53, 1045-1054)
    const double inner = std::min(picker.dial->width(), picker.dial->height()) / 2 - 28 - 28;
    QCOMPARE(picker.dial->numberPlace(15, 24), picker.dial->middle() + QPointF(inner, 0));
    for (int time = 20; time <= 80; time += 20) {
        scene.step(20);
        QVERIFY(std::abs(opacityOf(picker, Number, 3) - gone(spring, time)) < 0.002);
        QVERIFY(std::abs(opacityOf(picker, Leaving, 3) - 1 + gone(spring, time))
                < 0.002);
    }
    scene.step(1000);
    QCOMPARE(opacityOf(picker, Number, 3), 1.0);
    QCOMPARE(opacityOf(picker, Leaving, 3), -1.0);
}

// What turns round keeps its velocity, as a running transition of Compose does with a spring
void tst_TimeDial::numbersFadeBack()
{
    SteppedScene scene(pickerQml("hour: 1, minute: 25", expressive));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    const SpringDescription spring = Springs::expressiveDefaultEffects;
    picker.model->setMode(TimePickerModel::Minute);
    scene.step(0);
    scene.step(24);
    const SpringSimulation there(spring, 0.0, 1.0, 0.0);
    picker.model->setMode(TimePickerModel::Hour);
    scene.step(0);
    QVERIFY(std::abs(opacityOf(picker, Number, 3) - 1 + there.x(0.024)) < 0.002);
    const SpringSimulation back(spring, there.x(0.024), 0.0, there.dx(0.024));
    scene.step(16);
    QVERIFY(std::abs(opacityOf(picker, Leaving, 3) - back.x(0.016)) < 0.002);
    QVERIFY(std::abs(opacityOf(picker, Number, 3) - 1 + back.x(0.016)) < 0.002);
}

void tst_TimeDial::leavingNumbersOfAnotherLanguage()
{
    SteppedScene scene(pickerQml("hour: 1, minute: 25",
                                 expressive
                                         + "\nfunction textOf(index) { return "
                                           "dialItem.leavingNumberItem(index)?.text ?? \"\" }"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    const auto text = [&picker](int index) {
        QVariant said;
        QMetaObject::invokeMethod(picker.item, "textOf", Q_RETURN_ARG(QVariant, said),
                                  Q_ARG(QVariant, index));
        return said.toString();
    };
    picker.model->setMode(TimePickerModel::Minute);
    scene.step(0);
    scene.step(24);
    QCOMPARE(text(3), QStringLiteral("3"));
    picker.model->setLocale(QLocale(QLocale::Arabic, QLocale::Egypt));
    QCOMPARE(text(3), QStringLiteral("\u0663"));
}

// reset() shows the hours without a way
void tst_TimeDial::numbersAtOnce()
{
    SteppedScene scene(pickerQml("hour: 1, minute: 25", expressive));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.model->setMode(TimePickerModel::Minute);
    scene.step(0);
    scene.step(1000);
    QMetaObject::invokeMethod(picker.item, "reset");
    QCOMPARE(picker.dial->property("fading").toBool(), false);
    QCOMPARE(opacityOf(picker, Number, 3), 1.0);
    QVERIFY(std::abs(picker.angle() - 30) < 0.01);
}

static QQuickItem *button(const Picker &picker, const char *name)
{
    return picker.item->property(name).value<QQuickItem *>();
}

static bool isCorner(const QQuickItem *button, double radius)
{
    const auto *box = button->property("box").value<QObject *>();
    for (const char *name : { "topLeftRadius", "topRightRadius", "bottomLeftRadius",
                              "bottomRightRadius" }) {
        if (std::abs(box->property(name).toDouble() - radius) > 0.03) {
            qWarning("%s is %f, not %f", name, box->property(name).toDouble(), radius);
            return false;
        }
    }
    return true;
}

void tst_TimeDial::corners_data()
{
    addSchemes();
}

// The scenes period_select and period_deselect of tools/compose_reference: from a circle of 56 to
// a radius of 12 and back (compose material3: TimePicker.kt:3005-3010, ToggleButton.kt:176-181)
void tst_TimeDial::corners()
{
    QFETCH(bool, standard);
    SteppedScene scene(pickerQml("hour: 7, minute: 15", standard ? standardMotion : expressive));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    const SpringDescription spring =
            standard ? Springs::standardFastSpatial : Springs::expressiveFastSpatial;
    const QQuickItem *am = button(picker, "amItem");
    const QQuickItem *pm = button(picker, "pmItem");
    QVERIFY(isCorner(am, 12));
    QVERIFY(isCorner(pm, 28));
    picker.model->choosePeriod(true);
    scene.step(0);
    QVERIFY(isCorner(am, 12));
    QVERIFY(isCorner(pm, 28));
    for (int time = 20; time <= 200; time += 20) {
        scene.step(20);
        const double way = 16 * gone(spring, time);
        QVERIFY(isCorner(pm, 28 - way));
        // no rounder than a circle where the spring goes beyond it
        QVERIFY(isCorner(am, std::min(28.0, 12 + way)));
    }
    scene.step(1000);
    QVERIFY(isCorner(am, 28));
    QVERIFY(isCorner(pm, 12));
}

// Pressed it has the radius of the selected one, so the end of the press changes nothing
void tst_TimeDial::cornersOfAPressThatSelects()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15", expressive));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    const SpringDescription spring = Springs::expressiveFastSpatial;
    const QQuickItem *pm = button(picker, "pmItem");
    const QPoint place = pm->mapToScene(QPointF(28, 28)).toPoint();
    QTest::mousePress(picker.window, Qt::LeftButton, {}, place);
    scene.step(0);
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(40);
    QVERIFY(isCorner(pm, 28 - 16 * gone(spring, 40)));
    QTest::mouseRelease(picker.window, Qt::LeftButton, {}, place);
    QCOMPARE(picker.time(), TimeOfDay(19, 15));
    scene.step(0);
    scene.step(40);
    QVERIFY(isCorner(pm, 28 - 16 * gone(spring, 80)));
}

void tst_TimeDial::cornersTurnRoundFromRest()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15", expressive));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    const SpringDescription spring = Springs::expressiveFastSpatial;
    const QQuickItem *pm = button(picker, "pmItem");
    picker.model->choosePeriod(true);
    scene.step(0);
    scene.step(40);
    const double turned = 28 - 16 * gone(spring, 40);
    picker.model->choosePeriod(false);
    scene.step(0);
    scene.step(40);
    QVERIFY(isCorner(pm, turned + (28 - turned) * gone(spring, 40)));
}

void tst_TimeDial::noSpringOfMaterial3()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.model->choosePeriod(true);
    picker.model->setMode(TimePickerModel::Minute);
    scene.step(0);
    scene.step(20);
    QVERIFY(!picker.dial->property("fade").value<QObject *>());
    QCOMPARE(opacityOf(picker, Number, 3), 1.0);
    QCOMPARE(opacityOf(picker, Leaving, 3), -1.0);
    for (const char *name : { "amItem", "pmItem" })
        QVERIFY(!button(picker, name)->property("roundness").value<QObject *>());
}

// ------------------------------------------------------------------------------ drags

void tst_TimeDial::dragOverTheHours()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Fingers fingers(picker);
    fingers.press(0, picker.at(0, 100));
    SKIP_IF_ACTIVATION_LOST(scene);
    for (int i = 1; i <= 5; ++i)
        fingers.moveTo(0, picker.at(i * 20.8, 100));
    // measured: 20.8 is 1, 41.6 is 1, 62.4 is 2, 104 is 3
    QCOMPARE(picker.told(), QStringLiteral("1:15 2:15 3:15"));
    // at the finger's angle and without a way, and still the hour
    QVERIFY(std::abs(picker.angle() - 104) < 0.5);
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Hour));
    fingers.lift(0);
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Minute));
    QCOMPARE(picker.told(), QStringLiteral("1:15 2:15 3:15"));
}

void tst_TimeDial::dragOverTheMinutes()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 0"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.model->setMode(TimePickerModel::Minute);
    Fingers fingers(picker);
    fingers.press(0, picker.at(0, 100));
    SKIP_IF_ACTIVATION_LOST(scene);
    fingers.moveTo(0, picker.at(12, 100));
    for (int minute = 3; minute <= 8; ++minute)
        fingers.moveTo(0, picker.at(minute * 6, 100));
    QCOMPARE(picker.told(), QStringLiteral("7:2 7:3 7:4 7:5 7:6 7:7 7:8"));
    fingers.lift(0);
    QCOMPARE(picker.time(), TimeOfDay(7, 8));
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Minute));
}

// The hour it is on has another angle than the finger, and then come the minutes
void tst_TimeDial::dragGoesToItsNumber()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.model->setMode(TimePickerModel::Minute);
    Fingers fingers(picker);
    fingers.press(0, picker.at(90, 40));
    SKIP_IF_ACTIVATION_LOST(scene);
    fingers.moveTo(0, picker.at(140, 100));
    const double before = picker.angle();
    QCOMPARE(picker.time().minute(), 23);
    fingers.lift(0);
    scene.step(0);
    scene.step(100);
    const double middle = picker.angle();
    QVERIFY(std::abs(middle - (before + (138 - before) * eased(0.5))) < 0.01);
    scene.step(100);
    QVERIFY(std::abs(picker.angle() - 138) < 0.01);
}

void tst_TimeDial::dragToTheOtherRing()
{
    SteppedScene scene(pickerQml("hour: 3, minute: 15", "alwaysUse24HourFormat: true"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Fingers fingers(picker);
    fingers.press(0, picker.at(90, 110));
    SKIP_IF_ACTIVATION_LOST(scene);
    fingers.moveTo(0, picker.at(90, 90));
    QCOMPARE(picker.told(), QString());
    fingers.moveTo(0, picker.at(90, 80));
    QCOMPARE(picker.told(), QStringLiteral("15:15"));
    QCOMPARE(picker.dial->selectorDistance(), 72.0);
}

// flutter: gestures/recognizer.dart:721-737, gestures/constants.dart:65
void tst_TimeDial::dragBeginsAfterAWay()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Fingers fingers(picker);
    const QPoint from = picker.at(90, 100);
    fingers.press(0, from);
    SKIP_IF_ACTIVATION_LOST(scene);
    fingers.moveTo(0, from + QPoint(0, 17));
    QCOMPARE(picker.told(), QString());
    QVERIFY(std::abs(picker.angle() - 210) < 0.01);
    fingers.moveTo(0, from + QPoint(0, 19));
    QCOMPARE(picker.told(), QStringLiteral("3:15"));
    QVERIFY(std::abs(picker.angle() - 100.76) < 0.1);
    fingers.lift(0);

    // less is a tap, at the place of the lift
    picker.model->reset();
    picker.item->setProperty("told", QString());
    const QPoint start = picker.at(72, 100);
    fingers.press(0, start);
    fingers.moveTo(0, start + QPoint(3, 12));
    fingers.lift(0);
    QCOMPARE(picker.told(), QStringLiteral("3:15"));
}

// flutter: gestures/constants.dart:106
void tst_TimeDial::mouseDragBeginsAtOnce()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    QPoint at = picker.at(90, 100);
    QTest::mousePress(picker.window, Qt::LeftButton, {}, at);
    SKIP_IF_ACTIVATION_LOST(scene);
    QTest::mouseMove(picker.window, at += QPoint(0, 2));
    QCOMPARE(picker.told(), QString());
    QTest::mouseMove(picker.window, at += QPoint(0, 1));
    QCOMPARE(picker.told(), QStringLiteral("3:15"));
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Hour));
    QTest::mouseRelease(picker.window, Qt::LeftButton, {}, at);
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Minute));
}

// flutter: gestures/monodrag.dart:724-726, 752-770: a drag that is taken away has its end, a tap
// that is taken away was none
void tst_TimeDial::canceledDrag()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Fingers fingers(picker);
    fingers.press(0, picker.at(0, 100));
    SKIP_IF_ACTIVATION_LOST(scene);
    fingers.moveTo(0, picker.at(60, 100));
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Hour));
    picker.item->setEnabled(false);
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Minute));
    QCOMPARE(picker.time(), TimeOfDay(2, 15));
    picker.item->setEnabled(true);
    fingers.lift(0);

    picker.model->reset();
    fingers.press(0, picker.at(0, 100));
    picker.item->setEnabled(false);
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Hour));
    QCOMPARE(picker.time(), TimeOfDay(7, 15));
    picker.item->setEnabled(true);
    fingers.lift(0);
    QCOMPARE(picker.time(), TimeOfDay(7, 15));
}

// ------------------------------------------------------------------------- in a scroller

void tst_TimeDial::besideAScroller_data()
{
    QTest::addColumn<bool>("sideways");
    QTest::addColumn<bool>("both");
    QTest::addColumn<QPoint>("by");
    QTest::addColumn<bool>("dials");
    // Half of the way along the scroller's direction is the border (timedial.h)
    QTest::newRow("up and down: along") << false << false << QPoint(0, -6) << false;
    QTest::newRow("up and down: across") << false << false << QPoint(6, 0) << true;
    QTest::newRow("up and down: flat") << false << false << QPoint(6, -2) << true;
    QTest::newRow("up and down: just flat enough") << false << false << QPoint(6, -3) << true;
    QTest::newRow("up and down: steep") << false << false << QPoint(6, -5) << false;
    QTest::newRow("sideways: along") << true << false << QPoint(-6, 0) << false;
    QTest::newRow("sideways: across") << true << false << QPoint(0, 6) << true;
    QTest::newRow("sideways: steep") << true << false << QPoint(-2, 6) << true;
    QTest::newRow("both: across") << true << true << QPoint(0, -6) << false;
    QTest::newRow("both: along") << true << true << QPoint(-6, 0) << false;
}

void tst_TimeDial::besideAScroller()
{
    QFETCH(bool, sideways);
    QFETCH(bool, both);
    QFETCH(QPoint, by);
    QFETCH(bool, dials);
    const QByteArray size = both ? "contentWidth: 900; contentHeight: 1200"
            : sideways           ? "contentWidth: 900; contentHeight: 420"
                                 : "contentWidth: 310; contentHeight: 1200";
    SteppedScene scene("Flickable { width: 310; height: 420; " + size + "\n"
                       + pickerQml("hour: 7, minute: 15") + " }");
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Fingers fingers(picker);
    QPoint at = picker.at(90, 40);
    fingers.press(0, at);
    SKIP_IF_ACTIVATION_LOST(scene);
    for (int i = 0; i < 12; ++i) {
        fingers.moveTo(0, at += by);
        scene.step(16);
    }
    const double scrolled = std::abs(scene.root()->property("contentY").toDouble())
            + std::abs(scene.root()->property("contentX").toDouble());
    if (dials) {
        QCOMPARE(scrolled, 0.0);
        QVERIFY(!picker.told().isEmpty());
        QCOMPARE(picker.model->mode(), int(TimePickerModel::Hour));
        fingers.lift(0);
        QCOMPARE(picker.model->mode(), int(TimePickerModel::Minute));
    } else {
        QVERIFY(scrolled > 20);
        QCOMPARE(picker.told(), QString());
        fingers.lift(0);
        // it was no tap either
        QCOMPARE(picker.model->mode(), int(TimePickerModel::Hour));
        QCOMPARE(picker.told(), QString());
    }
}

void tst_TimeDial::oneLongStepInAScroller_data()
{
    QTest::addColumn<bool>("sideways");
    QTest::addColumn<QPoint>("by");
    QTest::addColumn<bool>("dials");
    // Both ways of the step are longer than what Flickable waits for, about 10
    QTest::newRow("up and down: across") << false << QPoint(24, -11) << true;
    QTest::newRow("up and down: along") << false << QPoint(11, -24) << false;
    QTest::newRow("sideways: across") << true << QPoint(-11, 24) << true;
    QTest::newRow("sideways: along") << true << QPoint(-24, 11) << false;
}

// A quick finger, whose first event is already beyond both distances: the dial loses nothing of it,
// and the scroller no more than it does by itself, which is up to the second event (Qt 6.11.3)
void tst_TimeDial::oneLongStepInAScroller()
{
    QFETCH(bool, sideways);
    QFETCH(QPoint, by);
    QFETCH(bool, dials);
    const QByteArray size = sideways ? "contentWidth: 900; contentHeight: 420"
                                     : "contentWidth: 310; contentHeight: 1200";
    // with the picker and, for the scroller's own way, with one that takes nothing
    double scrolled[2] = { 0.0, 0.0 };
    for (const bool enabled : { false, true }) {
        SteppedScene scene("Flickable { width: 310; height: 420; " + size + "\n"
                           + pickerQml("hour: 7, minute: 15", enabled ? "" : "enabled: false")
                           + " }");
        QVERIFY(scene.isValid());
        const Picker picker(scene);
        Fingers fingers(picker);
        QPoint at = picker.at(90, 40);
        fingers.press(0, at);
        SKIP_IF_ACTIVATION_LOST(scene);
        for (int i = 0; i < 3; ++i)
            fingers.moveTo(0, at += by);
        scrolled[enabled] = std::abs(scene.root()->property("contentY").toDouble())
                + std::abs(scene.root()->property("contentX").toDouble());
        if (enabled)
            QCOMPARE(picker.told().isEmpty(), !dials);
        fingers.lift(0);
        if (enabled) {
            QCOMPARE(picker.model->mode(),
                     int(dials ? TimePickerModel::Minute : TimePickerModel::Hour));
            QVERIFY(!picker.dial->keepTouchGrab());
        }
    }
    QVERIFY2(scrolled[0] > 10 || dials, qPrintable(QString::number(scrolled[0])));
    QCOMPARE(scrolled[1], dials ? 0.0 : scrolled[0]);
}

// Presses that become nothing leave the next one to the scroller
void tst_TimeDial::nothingHeldInAScroller()
{
    SteppedScene scene("Flickable { width: 310; height: 420; contentWidth: 310\n"
                       "contentHeight: 1200\n"
                       + pickerQml("hour: 7, minute: 15") + " }");
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Fingers fingers(picker);
    fingers.press(0, picker.at(210, 100));
    SKIP_IF_ACTIVATION_LOST(scene);
    scene.step(600);
    fingers.lift(0);
    QVERIFY(!picker.dial->keepTouchGrab());
    fingers.press(0, picker.at(90, 100));
    fingers.press(1, picker.at(270, 100));
    fingers.moveTo(0, picker.at(90, 100) + QPoint(-14, 0));
    fingers.lift(1);
    fingers.lift(0);
    QVERIFY(!picker.dial->keepTouchGrab());
    QPoint at = picker.at(90, 40);
    fingers.press(0, at);
    for (int i = 0; i < 6; ++i)
        fingers.moveTo(0, at += QPoint(0, -8));
    QVERIFY(scene.root()->property("contentY").toDouble() > 20);
    fingers.lift(0);
}

// As a window gets it: Qt sends the event of a tablet first and, where nothing takes that, one of a
// mouse with the device of the pen (the documentation of QTabletEvent; Qt 6.11.3:
// QGuiApplicationPrivate::processTabletEvent()). This is the second one.
struct Pen
{
    explicit Pen(QQuickWindow *window, bool eraser) : window(window), eraser(eraser) { }

    void press(QPointF place) { send(QEvent::MouseButtonPress, place); }
    void moveTo(QPointF place) { send(QEvent::MouseMove, place); }
    void lift(QPointF place) { send(QEvent::MouseButtonRelease, place); }

private:
    void send(QEvent::Type type, QPointF place)
    {
        static const QPointingDevice pen(QStringLiteral("pen of the dial"), 51,
                                         QInputDevice::DeviceType::Stylus,
                                         QPointingDevice::PointerType::Pen,
                                         QInputDevice::Capability::Position, 1, 1);
        static const QPointingDevice otherEnd(QStringLiteral("eraser of the pen"), 52,
                                              QInputDevice::DeviceType::Stylus,
                                              QPointingDevice::PointerType::Eraser,
                                              QInputDevice::Capability::Position, 1, 1);
        static quint64 time = 5000;
        QMouseEvent event(type, place, place, window->mapToGlobal(place),
                          type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
                          type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton,
                          Qt::NoModifier, eraser ? &otherEnd : &pen);
        event.setTimestamp(time += 16);
        QCoreApplication::sendEvent(window, &event);
    }

    QQuickWindow *window;
    bool eraser;
};

void tst_TimeDial::penInAScroller_data()
{
    QTest::addColumn<bool>("eraser");
    QTest::addColumn<QPoint>("by");
    QTest::addColumn<bool>("scrolls");
    QTest::addColumn<bool>("dials");
    for (const bool eraser : { false, true }) {
        const QByteArray end = eraser ? "eraser, " : "pen, ";
        QTest::newRow(end + "along") << eraser << QPoint(0, -6) << true << false;
        QTest::newRow(end + "across") << eraser << QPoint(6, 0) << false << true;
        QTest::newRow(end + "tap") << eraser << QPoint(0, 0) << false << true;
    }
}

// A pen scrolls as a finger does and has its distances, with either end (flutter:
// widgets/scroll_configuration.dart:29-38, gestures/events.dart:2552-2577)
void tst_TimeDial::penInAScroller()
{
    QFETCH(bool, eraser);
    QFETCH(QPoint, by);
    QFETCH(bool, scrolls);
    QFETCH(bool, dials);
    SteppedScene scene("Flickable { width: 310; height: 420; contentWidth: 310\n"
                       "contentHeight: 1200\n"
                       + pickerQml("hour: 7, minute: 15") + " }");
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Pen pen(picker.window, eraser);
    QPoint at = picker.at(90, by.isNull() ? 100 : 40);
    pen.press(at);
    SKIP_IF_ACTIVATION_LOST(scene);
    if (!by.isNull()) {
        for (int i = 0; i < 12; ++i) {
            pen.moveTo(at += by);
            scene.step(16);
            // 36 across, where a mouse has 2
            if (i == 4)
                QCOMPARE(picker.told(), QString());
        }
    }
    QCOMPARE(scene.root()->property("contentY").toDouble() > 20, scrolls);
    pen.lift(at);
    QCOMPARE(picker.time(), dials ? TimeOfDay(3, 15) : TimeOfDay(7, 15));
    QCOMPARE(picker.model->mode(), int(dials ? TimePickerModel::Minute : TimePickerModel::Hour));
    QVERIFY(!picker.dial->keepMouseGrab());
}

// A Flickable that has no more than it shows takes no part
void tst_TimeDial::whereNothingScrolls()
{
    SteppedScene scene("Flickable { width: 310; height: 420; contentWidth: 310\n"
                       "contentHeight: 420\n"
                       + pickerQml("hour: 7, minute: 15") + " }");
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Fingers fingers(picker);
    const QPoint from = picker.at(90, 100);
    fingers.press(0, from);
    SKIP_IF_ACTIVATION_LOST(scene);
    fingers.moveTo(0, from + QPoint(0, 19));
    QCOMPARE(picker.told(), QStringLiteral("3:15"));
}

// -------------------------------------------------------------------------- two fingers

void tst_TimeDial::secondFinger_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::newRow("Android") << QByteArray("Theme.Android");
    QTest::newRow("Linux") << QByteArray("Theme.Linux");
    QTest::newRow("Windows") << QByteArray("Theme.Windows");
    QTest::newRow("iOS") << QByteArray("Theme.IOS");
    QTest::newRow("macOS") << QByteArray("Theme.MacOS");
}

// It comes, moves and goes while the first one drags. Measured on Android and iOS: a finger that
// comes moves nothing, the drag goes by what the fingers move, and it ends with the last one.
void tst_TimeDial::secondFinger()
{
    QFETCH(QByteArray, platform);
    const bool apple = platform == "Theme.IOS" || platform == "Theme.MacOS";
    SteppedScene scene(pickerQml("hour: 7, minute: 15",
                                 "Component.onCompleted: platformOf(" + platform + ")"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    QCOMPARE(picker.dial->property("averagesFingers").toBool(), apple);
    picker.model->setMode(TimePickerModel::Minute);
    scene.step(0);
    scene.step(200);
    const auto angleOf = [](QPointF way) {
        return std::atan2(way.x(), -way.y()) * 180 / M_PI;
    };
    Fingers fingers(picker);
    QPoint middle = picker.dial->mapToScene(picker.dial->middle()).toPoint();
    // the way from the middle of the dial
    QPointF place(100, 0);
    fingers.press(0, middle + QPoint(60, 0));
    SKIP_IF_ACTIVATION_LOST(scene);
    fingers.moveTo(0, middle + QPoint(100, 0));
    QVERIFY(std::abs(picker.angle() - 90) < 0.01);
    fingers.press(1, middle + QPoint(-60, 60));
    QVERIFY(std::abs(picker.angle() - 90) < 0.01);
    // the second one, 50 down
    fingers.moveTo(1, middle + QPoint(-60, 110));
    place += QPointF(0, apple ? 25 : 50);
    QVERIFY(std::abs(picker.angle() - angleOf(place)) < 0.01);
    // the first one, 40 up, which has no say where the last one alone counts
    fingers.moveTo(0, middle + QPoint(100, -40));
    place += QPointF(0, apple ? -20 : 0);
    QVERIFY(std::abs(picker.angle() - angleOf(place)) < 0.01);
    fingers.lift(1);
    QVERIFY(std::abs(picker.angle() - angleOf(place)) < 0.01);
    // and now the first one goes on from there
    fingers.moveTo(0, middle + QPoint(100, 10));
    place += QPointF(0, 50);
    QVERIFY(std::abs(picker.angle() - angleOf(place)) < 0.01);
    fingers.lift(0);
    scene.step(0);
    scene.step(200);
    QVERIFY(picker.angle() > 90);
}

void tst_TimeDial::bothFingersMove_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::newRow("Android") << QByteArray("Theme.Android");
    QTest::newRow("iOS") << QByteArray("Theme.IOS");
}

// Measured: both 40 down in one frame is 40, and the first one lifted leaves the second
void tst_TimeDial::bothFingersMove()
{
    QFETCH(QByteArray, platform);
    SteppedScene scene(pickerQml("hour: 7, minute: 15",
                                 "Component.onCompleted: platformOf(" + platform + ")"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Fingers fingers(picker);
    const QPoint middle = picker.dial->mapToScene(picker.dial->middle()).toPoint();
    fingers.press(0, middle + QPoint(60, 0));
    SKIP_IF_ACTIVATION_LOST(scene);
    fingers.moveTo(0, middle + QPoint(100, 0));
    fingers.press(1, middle + QPoint(-60, 0));
    fingers.moveBoth(QPoint(0, 40), QPoint(0, 40));
    const double angle = 90 + std::atan2(40, 100) * 180 / M_PI;
    QVERIFY(std::abs(picker.angle() - angle) < 0.01);
    fingers.lift(0);
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Hour));
    fingers.moveTo(1, middle + QPoint(-60, 0));
    QVERIFY(std::abs(picker.angle() - 90) < 0.01);
    fingers.lift(1);
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Minute));
}

// Measured: the first one that is lifted is a tap at its place, and the lift of the other is none
void tst_TimeDial::twoRestingFingers()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Fingers fingers(picker);
    fingers.press(0, picker.at(90, 100));
    SKIP_IF_ACTIVATION_LOST(scene);
    fingers.press(1, picker.at(180, 100));
    QCOMPARE(picker.told(), QString());
    fingers.lift(0);
    QCOMPARE(picker.time(), TimeOfDay(3, 15));
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Minute));
    fingers.lift(1);
    QCOMPARE(picker.told(), QStringLiteral("3:15"));
    // and the next press is one of its own
    fingers.press(0, picker.at(180, 100));
    fingers.lift(0);
    QCOMPARE(picker.time(), TimeOfDay(3, 30));
}

void tst_TimeDial::dragAfterTheTapOfTheOther_data()
{
    QTest::addColumn<double>("first");
    QTest::newRow("12") << 0.0;
    QTest::newRow("3") << 90.0;
}

// Measured: a finger that rested while the other one was a tap still drags, from the place of that
// one and after 36 pixels
void tst_TimeDial::dragAfterTheTapOfTheOther()
{
    QFETCH(double, first);
    SteppedScene scene(pickerQml("hour: 7, minute: 15"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Fingers fingers(picker);
    fingers.press(0, picker.at(first, 100));
    SKIP_IF_ACTIVATION_LOST(scene);
    fingers.press(1, picker.at(180, 100));
    fingers.lift(0);
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Minute));
    scene.step(0);
    scene.step(200);
    QVERIFY(std::abs(picker.angle() - 90) < 0.01);
    // 26 pixels
    fingers.moveTo(1, picker.at(195, 100));
    QVERIFY(std::abs(picker.angle() - 90) < 0.01);
    const double measured[2][3] = { { 336.21, 331.32, 330.00 }, { 75.00, 45.00, 15.00 } };
    for (int i = 0; i < 3; ++i) {
        fingers.moveTo(1, picker.at(210 + 15 * i, 100));
        // the test's fingers are on whole pixels
        QVERIFY2(std::abs(picker.angle() - measured[first == 0.0 ? 0 : 1][i]) < 0.6,
                 qPrintable(QString::number(picker.angle())));
    }
    // the other way ends in the middle between two minutes
    if (first == 0.0)
        QCOMPARE(picker.time().minute(), 55);
    fingers.lift(1);
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Minute));
    // without a way it does nothing
    picker.model->reset();
    picker.item->setProperty("told", QString());
    fingers.press(0, picker.at(first, 100));
    fingers.press(1, picker.at(180, 100));
    fingers.lift(0);
    const QString told = picker.told();
    fingers.lift(1);
    QCOMPARE(picker.told(), told);
}

// ---------------------------------------------------------------- what an app does meanwhile

void tst_TimeDial::resetFromTheHandler_data()
{
    QTest::addColumn<QByteArray>("handler");
    QTest::addColumn<bool>("drags");
    QTest::addColumn<QString>("told");
    const QByteArray told = "Component.onCompleted: timeChanged.connect(() => reset())";
    const QByteArray seen = "onSelectedTimeChanged: reset()";
    QTest::newRow("timeChanged, tap") << told << false << QStringLiteral("3:15");
    QTest::newRow("timeChanged, drag") << told << true << QStringLiteral("2:15");
    // the time that is not chosen any more is not told either
    QTest::newRow("selectedTimeChanged, tap") << seen << false << QString();
    QTest::newRow("selectedTimeChanged, drag") << seen << true << QString();
}

// It begins again with the hour, and what is left of the tap or of the drag does nothing
void tst_TimeDial::resetFromTheHandler()
{
    QFETCH(QByteArray, handler);
    QFETCH(bool, drags);
    SteppedScene scene(pickerQml("hour: 7, minute: 15", handler));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Fingers fingers(picker);
    fingers.press(0, picker.at(drags ? 0 : 90, 100));
    SKIP_IF_ACTIVATION_LOST(scene);
    if (drags) {
        fingers.moveTo(0, picker.at(60, 100));
        fingers.moveTo(0, picker.at(90, 100));
    }
    fingers.lift(0);
    QCOMPARE(picker.time(), TimeOfDay(7, 15));
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Hour));
    QTEST(picker.told(), "told");
    scene.step(0);
    scene.step(200);
    QVERIFY(std::abs(picker.angle() - 210) < 0.01);
}

void tst_TimeDial::resetUnderAFinger_data()
{
    QTest::addColumn<bool>("drags");
    QTest::newRow("resting") << false;
    QTest::newRow("dragging") << true;
}

// The gesture ends with it, and the next press is one of its own
void tst_TimeDial::resetUnderAFinger()
{
    QFETCH(bool, drags);
    SteppedScene scene(pickerQml("hour: 7, minute: 15"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Fingers fingers(picker);
    fingers.press(0, picker.at(0, 100));
    SKIP_IF_ACTIVATION_LOST(scene);
    if (drags)
        fingers.moveTo(0, picker.at(60, 100));
    QCOMPARE(picker.time(), TimeOfDay(drags ? 2 : 7, 15));
    picker.item->setProperty("told", QString());
    QVERIFY(QMetaObject::invokeMethod(picker.item, "reset"));
    if (drags)
        fingers.moveTo(0, picker.at(90, 100));
    fingers.lift(0);
    QCOMPARE(picker.told(), QString());
    QCOMPARE(picker.time(), TimeOfDay(7, 15));
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Hour));
    QVERIFY(std::abs(picker.angle() - 210) < 0.01);
    fingers.press(0, picker.at(90, 100));
    fingers.lift(0);
    QCOMPARE(picker.told(), QStringLiteral("3:15"));
}

// Nothing of the picker's own does it, but a part of an app that knows the model may
void tst_TimeDial::otherModeFromTheHandler()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15",
                                 "Component.onCompleted: timeChanged.connect(() => model.mode = 0)"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.model->setMode(TimePickerModel::Minute);
    picker.tap(picker.at(0, 100));
    QCOMPARE(picker.time(), TimeOfDay(7, 0));
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Hour));
}

// The keyboard presses the minute while a finger drags: it goes on with that
void tst_TimeDial::otherModeUnderAFinger()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Fingers fingers(picker);
    fingers.press(0, picker.at(0, 100));
    SKIP_IF_ACTIVATION_LOST(scene);
    fingers.moveTo(0, picker.at(60, 100));
    picker.model->setMode(TimePickerModel::Minute);
    QCOMPARE(picker.told(), QStringLiteral("2:15"));
    fingers.moveTo(0, picker.at(120, 100));
    QCOMPARE(picker.told(), QStringLiteral("2:15 2:20"));
    fingers.lift(0);
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Minute));
    QCOMPARE(picker.time(), TimeOfDay(2, 20));
}

void tst_TimeDial::formatFromTheHandler()
{
    SteppedScene scene(pickerQml(
            "hour: 19, minute: 15",
            "Component.onCompleted: timeChanged.connect(() => alwaysUse24HourFormat = true)"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    picker.tap(picker.at(90, 100));
    QCOMPARE(picker.time(), TimeOfDay(15, 15));
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Minute));
    QCOMPARE(picker.model->numbers().size(), 12);
    scene.step(0);
    scene.step(200);
    QCOMPARE(picker.dial->selectorDistance(), 100.0);
    picker.model->setMode(TimePickerModel::Hour);
    QCOMPARE(picker.model->numbers().size(), 24);
    QCOMPARE(picker.dial->selectorDistance(), 72.0);
}

void tst_TimeDial::goneFromTheHandler_data()
{
    QTest::addColumn<bool>("drags");
    QTest::addColumn<bool>("mouse");
    QTest::newRow("tap of a finger") << false << false;
    QTest::newRow("drag of a finger") << true << false;
    QTest::newRow("tap of a mouse") << false << true;
    QTest::newRow("drag of a mouse") << true << true;
}

// The app takes the picker away with the first time it is told
void tst_TimeDial::goneFromTheHandler()
{
    QFETCH(bool, drags);
    QFETCH(bool, mouse);
    SteppedScene scene("Item { width: 310; height: 420 }");
    QVERIFY(scene.isValid());
    QQmlComponent component(qmlEngine(scene.root()));
    component.setData("import QtQuick\nimport Material3\n" + pickerQml("hour: 7, minute: 15"),
                      QUrl());
    QPointer<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    QVERIFY2(item, qPrintable(component.errorString()));
    item->setParent(scene.root());
    item->setParentItem(scene.root());
    const Picker picker(scene);
    connect(picker.model, &TimePickerModel::timeChosen, this, [&item] {
        // as a Loader does
        item->setParentItem(nullptr);
        item->deleteLater();
    });
    const QPoint from = picker.at(0, 100);
    const QPoint to = drags ? picker.at(60, 100) : from;
    QQuickWindow *window = picker.window;
    if (mouse) {
        QTest::mousePress(window, Qt::LeftButton, {}, from);
        if (drags)
            QTest::mouseMove(window, to);
        QTest::mouseRelease(window, Qt::LeftButton, {}, to);
    } else {
        QTest::touchEvent(window, touchDevice()).press(0, from, window);
        if (drags)
            QTest::touchEvent(window, touchDevice()).move(0, to, window);
        QTest::touchEvent(window, touchDevice()).release(0, to, window);
    }
    QCoreApplication::processEvents();
    scene.frame();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!item);
}

// Stands in for the platform, whose QInputMethod::commit() does nothing here: what an app does when
// it hears of the text that a press on the dial ends (textfield/composedtext.h)
class TextHandler
{
public:
    explicit TextHandler(const std::function<void()> &handler)
        : m_platform(ComposedText::commitOnPlatform)
    {
        s_handler = handler;
        s_calls = 0;
        ComposedText::commitOnPlatform = [] {
            ++s_calls;
            s_handler();
        };
    }
    Q_DISABLE_COPY_MOVE(TextHandler)
    ~TextHandler() { ComposedText::commitOnPlatform = m_platform; }
    int calls() const { return s_calls; }

private:
    void (*m_platform)();
    static inline std::function<void()> s_handler;
    static inline int s_calls = 0;
};

static QByteArray besideAField(const QByteArray &picker)
{
    return "Item { width: 310; height: 460\n"
           "TextInput { objectName: \"field\"; y: 430; width: 310; height: 30 }\n" + picker + " }";
}

static bool focusField(const SteppedScene &scene)
{
    auto *field = scene.find(QStringLiteral("field"));
    QQuickWindow *window = scene.root()->window();
    window->requestActivate();
    if (!field || !QTest::qWaitForWindowActive(window))
        return false;
    field->forceActiveFocus();
    return QGuiApplication::focusObject() == field;
}

void tst_TimeDial::handlerOfTheText_data()
{
    QTest::addColumn<QByteArray>("handler");
    QTest::addColumn<bool>("drags");
    for (const bool drags : { false, true }) {
        const QByteArray how = drags ? "drag, " : "tap, ";
        QTest::newRow(how + "nothing") << QByteArray() << drags;
        QTest::newRow(how + "reset") << QByteArray("reset()") << drags;
        QTest::newRow(how + "hidden") << QByteArray("visible = false") << drags;
        QTest::newRow(how + "disabled") << QByteArray("enabled = false") << drags;
        // as a Loader does
        QTest::newRow(how + "destroyed") << QByteArray("parent = null; destroy()") << drags;
    }
}

// A picker that is gone, hidden or begun again by then chooses nothing
void tst_TimeDial::handlerOfTheText()
{
    QFETCH(QByteArray, handler);
    QFETCH(bool, drags);
    SteppedScene scene(besideAField(
            "Component { id: maker; "
            + pickerQml("hour: 7, minute: 15", "function act() { " + handler + " }")
            + " }\nComponent.onCompleted: maker.createObject(this)"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    const QPointer<QQuickItem> item(picker.item);
    QVERIFY(focusField(scene));
    int told = 0;
    connect(picker.model, &TimePickerModel::timeChosen, this, [&told] { ++told; });
    std::optional<TextHandler> text;
    text.emplace([item] { QMetaObject::invokeMethod(item, "act"); });
    Fingers fingers(picker);
    const QPoint to = picker.at(90, 100);
    fingers.press(0, drags ? picker.at(0, 100) : to);
    SKIP_IF_ACTIVATION_LOST(scene);
    if (drags)
        QTest::touchEvent(picker.window, touchDevice()).move(0, to, picker.window);
    QTest::touchEvent(picker.window, touchDevice()).release(0, to, picker.window);
    QCoreApplication::processEvents();
    QCOMPARE(text->calls(), 1);
    QCOMPARE(told, handler.isEmpty() ? 1 : 0);
    if (item && !handler.isEmpty()) {
        QCOMPARE(picker.time(), TimeOfDay(7, 15));
        QCOMPARE(picker.model->mode(), int(TimePickerModel::Hour));
        QVERIFY(std::abs(picker.angle() - 210) < 0.01);
    }
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(item.isNull(), handler.contains("destroy"));
    if (!item || handler.isEmpty())
        return;
    // nothing is left of that press
    text.reset();
    item->setVisible(true);
    item->setEnabled(true);
    fingers.press(0, to);
    fingers.lift(0);
    QCOMPARE(told, 1);
}

// At once, as only C++ can. Not by a press: Qt Quick itself still uses the item then
void tst_TimeDial::deletedByTheHandlerOfTheText()
{
    SteppedScene scene(besideAField(pickerQml("hour: 7, minute: 15")));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    QVERIFY(focusField(scene));
    int told = 0;
    connect(picker.model, &TimePickerModel::timeChosen, this, [&told] { ++told; });
    const QPointer<QQuickItem> item(picker.item);
    const TextHandler text([item] { delete item.data(); });
    picker.dial->tap(QPointF(10, 10));
    QCOMPARE(text.calls(), 1);
    QVERIFY(!item);
    QCOMPARE(told, 0);
}

void tst_TimeDial::formatUnderAFinger()
{
    SteppedScene scene(pickerQml("hour: 7, minute: 15"));
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    Fingers fingers(picker);
    fingers.press(0, picker.at(0, 100));
    SKIP_IF_ACTIVATION_LOST(scene);
    fingers.moveTo(0, picker.at(60, 72));
    QCOMPARE(picker.time(), TimeOfDay(2, 15));
    picker.model->setAlwaysUse24HourFormat(true);
    QCOMPARE(picker.model->numbers().size(), 24);
    fingers.moveTo(0, picker.at(61, 72));
    QCOMPARE(picker.time(), TimeOfDay(14, 15));
    fingers.lift(0);
    QCOMPARE(picker.model->mode(), int(TimePickerModel::Minute));
}

void tst_TimeDial::inkOfAPress_data()
{
    QTest::addColumn<bool>("scrolls");
    QTest::newRow("alone") << false;
    QTest::newRow("in a scroller") << true;
}

// Measured in the original's dialog, where nothing scrolls: the ink of the minute, of AM and of PM
// comes with the press. In a scroller a finger's tap has a rival and waits 100 ms.
void tst_TimeDial::inkOfAPress()
{
    QFETCH(bool, scrolls);
    SteppedScene scene("Flickable { width: 310; height: 420; contentHeight: "
                       + QByteArray(scrolls ? "900" : "420") + "\ncontentWidth: 310\n"
                       + pickerQml("hour: 7, minute: 15") + " }");
    QVERIFY(scene.isValid());
    const Picker picker(scene);
    for (const char *name : { "minuteItem", "pmItem" }) {
        auto *button = picker.item->property(name).value<QQuickItem *>();
        QVERIFY(button);
        QObject *tapDown = button->property("box").value<QObject *>()->property("tapDown")
                                   .value<QObject *>();
        const QPoint place = button->mapToScene(QPointF(20, 24)).toPoint();
        QTest::touchEvent(picker.window, touchDevice()).press(0, place, picker.window);
        QCoreApplication::processEvents();
        SKIP_IF_ACTIVATION_LOST(scene);
        QCOMPARE(tapDown->property("down").toBool(), !scrolls);
        scene.step(0);
        scene.step(100);
        scene.step(1);
        QCOMPARE(tapDown->property("down").toBool(), true);
        QTest::touchEvent(picker.window, touchDevice()).release(0, place, picker.window);
        QCoreApplication::processEvents();
        QCOMPARE(tapDown->property("down").toBool(), false);
    }
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_TimeDial>(argc, argv);
}

#include "tst_timedial.moc"
