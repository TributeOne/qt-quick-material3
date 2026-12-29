// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include <QtGui/QPointingDevice>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtCore/QElapsedTimer>
#include <QtCore/QRegularExpression>

#include <algorithm>
#include <cmath>

// What a finger does with the pages of a CalendarDatePicker at the first and the last month, move
// by move, and which month it leaves them on.
//
// The numbers of the original are those of a run of its CalendarDatePicker (material_ui 1.14.0,
// flutter 3.47.9, a page of 360, one move of 20 every 16 ms) under the same moves. It is mirrored
// and symmetrical in that too, and so one table does for both ends and both layouts.
//
// A scene has the pages in an item of 360 with the objectName "pages" and tells by the property
// `place` how far they are from where they were, in pixels: above 0 for a later page. Only
// endsQml() knows what the pages are of.
class tst_DatePickerEnds : public QObject
{
    Q_OBJECT

private slots:
    void init();

    void drags_data();
    void drags();
    void behindThePress_data();
    void behindThePress();
    void goesBackToTheEnd_data();
    void goesBackToTheEnd();
    void turnedRoundBeyondTheEnd();
    void furtherThanHalfOfAPage();
    void arrowBeyondTheEnd();
    void resetBeyondTheEnd();
    void half_data();
    void half();
    void slowStroke();
    void asTheOriginal_data();
    void asTheOriginal();
    void restAsInCompose_data();
    void restAsInCompose();
};

using Places = QList<double>;

static constexpr int width = 360;

void tst_DatePickerEnds::init()
{
    QTest::failOnWarning(
            QRegularExpression(QStringLiteral("TypeError|ReferenceError|Binding loop|Unable to")));
}

static QByteArray endsQml(const QByteArray &platform, const QByteArray &day, bool mirrored,
                          const QByteArray &variant)
{
    return "Item {\n"
           "    readonly property Item view: picker.pagesItem.view\n"
           "    property real from: 0\n"
           "    readonly property real place: (picker.mirrored ? -1 : 1) * (view.contentX - from)\n"
           "    readonly property int month: picker.pagesItem.dates.shownMonth\n"
           "    property int told: 0\n"
           // wider than the picker, so that a finger can go on where the pages end
           "    width: 1000; height: 388\n"
           "    CalendarDatePicker {\n"
           "        id: picker\n"
           "        objectName: \"pages\"\n"
           "        x: 320; width: 360; height: 388\n"
           "        LayoutMirroring.enabled: "
            + QByteArray(mirrored ? "true" : "false")
            + "\n        Theme.platform: Theme." + platform
            + "\n        Theme.styleVariant: Theme." + variant
            + "\n        landscape: false\n"
              "        firstDate: new Date(2015, 10, 1); lastDate: new Date(2016, 11, 31)\n"
              "        currentDate: new Date(2016, 0, 3); initialDate: new Date("
            + day
            + ")\n        onDisplayedMonthChanged: parent.told++\n"
              "    }\n"
              "}";
}
static const QByteArray firstMonth = "2015, 10, 15";
static const QByteArray middleMonth = "2016, 0, 15";
static const QByteArray lastMonth = "2016, 11, 15";

// A finger on the pages, whose way is told in their direction: above 0 goes on to later ones
class Pages
{
public:
    Pages(const QByteArray &platform, const QByteArray &day, bool mirrored = false,
          const QByteArray &variant = "Material3")
        : m_scene(endsQml(platform, day, mirrored, variant)), m_sign(mirrored ? 1 : -1)
    {
        if (!m_scene.isValid())
            return;
        frame();
        frame();
        m_scene.root()->setProperty("from", view()->property("contentX"));
        const auto *pages = m_scene.find(QStringLiteral("pages"));
        m_at = pages->mapToScene(QPointF(pages->width() / 2, 220)).toPoint();
    }

    bool isValid() const { return m_scene.isValid(); }
    const SteppedScene &scene() const { return m_scene; }
    QQuickItem *view() const { return m_scene.root()->property("view").value<QQuickItem *>(); }
    double place() const { return m_scene.root()->property("place").toDouble(); }
    double pageFrom() const { return place() / width; }
    int told() const { return m_scene.root()->property("told").toInt(); }
    // Counted from January of the year 0
    int month() const { return m_scene.root()->property("month").toInt(); }
    bool isMoving() const
    {
        return m_scene.find(QStringLiteral("pages"))
                ->property("pagesItem")
                .value<QObject *>()
                ->property("moving")
                .toBool();
    }

    void press() { touch().press(0, m_at, window()); }
    Places go(int by, int steps)
    {
        Places places;
        for (int i = 0; i < steps; ++i) {
            m_at.rx() += m_sign * by;
            touch().move(0, m_at, window());
            frame();
            m_scene.step(16);
            places << place();
        }
        return places;
    }
    // The finger has stopped by the clock of the program (reveal/flickablevelocity_p.h)
    void stand()
    {
        QElapsedTimer stands;
        stands.start();
        while (stands.elapsed() < 80)
            QTest::qWait(20);
    }
    void lift() { touch().release(0, m_at, window()); }
    // So many places, one for every so many milliseconds, with that of the lift
    Places rest(int each, int count)
    {
        m_scene.step(0);
        Places places { place() };
        while (places.size() < count) {
            m_scene.step(each);
            places << place();
        }
        return places;
    }
    // A place for every 50 ms after the lift, with that of the lift, until they rest
    Places rest()
    {
        Places places { place() };
        for (int i = 0; i < 60 && (i < 2 || isMoving()); ++i) {
            for (int j = 0; j < 5; ++j)
                m_scene.step(10);
            places << place();
        }
        return places;
    }
    void frame() const
    {
        QSignalSpy spy(window(), &QQuickWindow::afterAnimating);
        window()->update();
        QVERIFY(spy.wait(5000));
        QCoreApplication::processEvents();
    }

private:
    QQuickWindow *window() const { return m_scene.root()->window(); }
    QTest::QTouchEventSequence touch() const
    {
        static QPointingDevice *device = QTest::createTouchDevice();
        return QTest::touchEvent(window(), device);
    }

    SteppedScene m_scene;
    int m_sign;
    QPoint m_at;
};

static QByteArray said(const Places &places)
{
    QByteArray all;
    for (const double place : places)
        all += QByteArray::number(place, 'f', 2) + ' ';
    return all;
}

static bool same(const Places &places, const Places &expected, int sign)
{
    return std::equal(places.begin(), places.end(), expected.begin(), expected.end(),
                      [sign](double a, double b) { return std::abs(a - sign * b) < 0.02; });
}

struct Stroke
{
    int by;
    int steps;
};
using Strokes = QList<Stroke>;

void tst_DatePickerEnds::drags_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<bool>("atLast");
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<Strokes>("strokes");
    QTest::addColumn<Places>("places");

    // Above 0 is beyond the end. Flickable counts from the place of the press (Qt 6.11.3:
    // qquickflickable.cpp:1329-1344, 1383): a drag against an end at which it stops has not begun
    // while the finger is on that side of the press, and the way beyond an end has to come back
    // before the pages do. The original counts from move to move (flutter:
    // widgets/scroll_physics.dart:850-893) and its pages turn with the finger. The first two moves
    // of a drag are lost here, where the original loses the first one.
    const Strokes against { { 20, 6 }, { -20, 14 } };
    const Strokes over { { -20, 4 }, { 20, 8 }, { -20, 8 } };
    struct Case
    {
        const char *name;
        QByteArray platform;
        Strokes strokes;
        Places places;
    };
    const Case cases[] = {
        // the original: 0 six times, then -20 -40 -60 -80 -100 -120 -140 -160 -180 -200 -220 -240
        // -260 -280
        { "against it and back, Android", "Android", against,
          { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -20, -40, -60, -80, -100, -120 } },
        // the original: 0 -20 -40 -60, -40 -20 0 0 0 0 0 0, -20 -40 -60 -80 -100 -120 -140 -160
        { "over it and back, Android", "Android", over,
          { 0, 0, -20, -40, -20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -20, -40 } },
        // Beyond the end Flickable goes half of the finger's way (qquickflickable.cpp:1361-1378).
        // The original goes 0.52 of it on iOS, and less the further it is (flutter:
        // widgets/scroll_physics.dart:704-752): 0 1.17 20.08 29.35 38.12 46.44, 37.51 28.09 18.16
        // 7.65 -6.25 -26.25 -46.25 -66.25 -86.25 -106.25 -126.25 -146.25 -166.25 -186.25
        { "against it and back, iOS", "IOS", against,
          { 0, 0, 10, 20, 30, 40, 30, 20, 10, 0, -20, -40, -60, -80, -100, -120, -140, -160, -180,
            -200 } },
        // the original: 0 -1.17 -21.17 -41.17, -21.17 -1.17 18.83 28.17 37.01 45.38 53.32 60.87,
        // 52.70 44.10 35.05 25.50 15.42 4.75 -11.60 -31.60
        { "over it and back, iOS", "IOS", over,
          { 0, 0, -20, -40, -20, 0, 10, 20, 30, 40, 50, 60, 50, 40, 30, 20, 10, 0, -20, -40 } },
        // the original goes 0.26 of the way on macOS, and all of it on the way back: 0 1.17 17.82
        // 22.51 27.08 31.53, 11.53 -8.47 -28.47 -48.47 and on to -248.47
        { "against it and back, macOS", "MacOS", against,
          { 0, 0, 10, 20, 30, 40, 30, 20, 10, 0, -20, -40, -60, -80, -100, -120, -140, -160, -180,
            -200 } },
    };
    for (const Case &drag : cases) {
        for (const bool atLast : { true, false }) {
            for (const bool mirrored : { false, true }) {
                QTest::addRow("%s, the %s month%s", drag.name, atLast ? "last" : "first",
                              mirrored ? ", mirrored" : "")
                        << drag.platform << atLast << mirrored << drag.strokes << drag.places;
            }
        }
    }
}

void tst_DatePickerEnds::drags()
{
    QFETCH(QByteArray, platform);
    QFETCH(bool, atLast);
    QFETCH(bool, mirrored);
    QFETCH(Strokes, strokes);
    QFETCH(Places, places);
    Pages pages(platform, atLast ? lastMonth : firstMonth, mirrored);
    QVERIFY(pages.isValid());
    const int sign = atLast ? 1 : -1;
    pages.press();
    Places found;
    for (const Stroke &stroke : std::as_const(strokes))
        found += pages.go(sign * stroke.by, stroke.steps);
    SKIP_IF_ACTIVATION_LOST(pages.scene());
    QVERIFY2(same(found, places, sign), said(found).constData());
    pages.stand();
    pages.lift();
    pages.rest();
    // the month that has more than half of the picker
    const bool turned = std::abs(places.constLast()) > width / 2.0;
    QCOMPARE(pages.pageFrom(), turned ? -sign : 0);
    QCOMPARE(pages.told(), turned ? 1 : 0);
}

void tst_DatePickerEnds::behindThePress_data()
{
    QTest::addColumn<int>("by");
    QTest::newRow("moves of 1") << 1;
    QTest::newRow("moves of 4") << 4;
    QTest::newRow("moves of 12") << 12;
    QTest::newRow("moves of 20") << 20;
}

// Against the end first and then back: how far behind the place of the press the finger is when
// the pages first go with it. The original's go at once (docs/known-differences.md).
void tst_DatePickerEnds::behindThePress()
{
    QFETCH(int, by);
    for (const bool atLast : { true, false }) {
        Pages pages("Android", atLast ? lastMonth : firstMonth);
        QVERIFY(pages.isValid());
        const int sign = atLast ? 1 : -1;
        const int out = 120 / by;
        pages.press();
        pages.go(sign * by, out);
        QCOMPARE(pages.place(), 0.0);
        int behind = -out * by;
        Places last;
        while (behind < 100 && (last.isEmpty() || last.constLast() == 0.0)) {
            last = pages.go(-sign * by, 1);
            behind += by;
        }
        SKIP_IF_ACTIVATION_LOST(pages.scene());
        qInfo("moves of %d, %s month: the pages go %d behind the press, at %.2f", by,
              atLast ? "last" : "first", behind, last.constLast());
        // two moves that are more than Flickable's 10 away, and the one that shows it
        const int second = (10 / by + 2) * by;
        QVERIFY(behind >= second && behind <= second + by);
        pages.stand();
        pages.lift();
        pages.rest();
    }
}

void tst_DatePickerEnds::goesBackToTheEnd_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<double>("beyond");
    // The original: 0 on Android, 75.76 on iOS and 48.19 on macOS
    QTest::newRow("Android") << QByteArray("Android") << 0.0;
    QTest::newRow("iOS") << QByteArray("IOS") << 80.0;
    QTest::newRow("macOS") << QByteArray("MacOS") << 80.0;
}

// Let go beyond the end, the pages go back to it. On which curve is Flickable's, as in every list
// of the library: 80 72 54 13 4 1 0 for each 50 ms. The original has a spring for it: 75.76 64.19
// 46.12 31.07 20.32 13.11 8.39 5.35 3.41 2.17 1.38 0 on iOS.
void tst_DatePickerEnds::goesBackToTheEnd()
{
    QFETCH(QByteArray, platform);
    QFETCH(double, beyond);
    for (const bool atLast : { true, false }) {
        Pages pages(platform, atLast ? lastMonth : firstMonth);
        QVERIFY(pages.isValid());
        const int sign = atLast ? 1 : -1;
        pages.press();
        const Places way = pages.go(sign * 20, 10);
        SKIP_IF_ACTIVATION_LOST(pages.scene());
        QVERIFY2(std::abs(way.constLast() - sign * beyond) < 0.02, said(way).constData());
        pages.stand();
        pages.lift();
        const Places back = pages.rest();
        for (qsizetype i = 1; i < back.size(); ++i)
            QVERIFY2(std::abs(back[i]) <= std::abs(back[i - 1]), said(back).constData());
        QVERIFY2(back.size() <= 12, said(back).constData());
        QCOMPARE(pages.place(), 0.0);
        QCOMPARE(pages.told(), 0);
    }
}

// On its way back to the end a finger lets go in the move: half of a page more does not reach the
// month beside from beyond the end (flutter: widgets/page_view.dart:590-598), also when the pages
// have come to the end
void tst_DatePickerEnds::turnedRoundBeyondTheEnd()
{
    for (const bool atLast : { true, false }) {
        // the clock is a real one: a stroke that a busy machine made slower is made again
        bool quick = false;
        for (int attempt = 0; attempt < 20 && !quick; ++attempt) {
            Pages pages("IOS", atLast ? lastMonth : firstMonth);
            QVERIFY(pages.isValid());
            const int sign = atLast ? 1 : -1;
            pages.press();
            pages.go(sign * 20, 10);
            QElapsedTimer since;
            since.start();
            pages.go(-sign * 20, 3);
            quick = since.elapsed() < 90;
            QCOMPARE(pages.place(), sign * 50.0);
            const double velocity = pages.view()->property("horizontalVelocity").toDouble();
            QVERIFY2(std::abs(velocity) > 100, QByteArray::number(velocity).constData());
            pages.lift();
            pages.rest();
            QCOMPARE(pages.pageFrom(), 0.0);
            QCOMPARE(pages.told(), 0);
        }
        QVERIFY(quick);
    }
}

// There is no month beyond the end, however far they are pulled
void tst_DatePickerEnds::furtherThanHalfOfAPage()
{
    for (const bool atLast : { true, false }) {
        Pages pages("IOS", atLast ? lastMonth : firstMonth);
        QVERIFY(pages.isValid());
        const int month = pages.month();
        const int sign = atLast ? 1 : -1;
        pages.press();
        pages.go(sign * 40, 12);
        QCOMPARE(pages.place(), sign * 200.0);
        QCOMPARE(pages.month(), month);
        QCOMPARE(pages.told(), 0);
        pages.lift();
        pages.rest();
        QCOMPARE(pages.place(), 0.0);
        QCOMPARE(pages.month(), month);
        QCOMPARE(pages.told(), 0);
    }
}

// The arrow goes to the month beside the end, and the finger has the pages no longer
void tst_DatePickerEnds::arrowBeyondTheEnd()
{
    for (const bool atLast : { true, false }) {
        for (const bool lifted : { false, true }) {
            Pages pages("IOS", atLast ? lastMonth : firstMonth);
            QVERIFY(pages.isValid());
            const int sign = atLast ? 1 : -1;
            pages.press();
            pages.go(sign * 40, 12);
            QCOMPARE(pages.place(), sign * 200.0);
            if (lifted)
                pages.lift();
            auto *item = pages.scene().find(QStringLiteral("pages"));
            auto *arrow = item->property(atLast ? "previousButton" : "nextButton")
                                  .value<QQuickItem *>();
            QVERIFY(arrow);
            QMetaObject::invokeMethod(arrow, "click");
            QCoreApplication::processEvents();
            if (!lifted) {
                pages.go(sign * 5, 3);
                pages.lift();
            }
            pages.rest();
            QCOMPARE(pages.pageFrom(), -sign);
            QCOMPARE(pages.told(), 1);
        }
    }
}

// Another month is shown at once, and the way back to the end does not go on
void tst_DatePickerEnds::resetBeyondTheEnd()
{
    for (const bool lifted : { false, true }) {
        Pages pages("IOS", lastMonth);
        QVERIFY(pages.isValid());
        auto *item = pages.scene().find(QStringLiteral("pages"));
        item->setProperty("initialDate", QDateTime(QDate(2016, 6, 15), QTime(0, 0)));
        pages.press();
        pages.go(20, 10);
        QCOMPARE(pages.place(), 80.0);
        if (lifted)
            pages.lift();
        QMetaObject::invokeMethod(item, "reset");
        QCoreApplication::processEvents();
        QCOMPARE(pages.month(), 2016 * 12 + 5);
        QCOMPARE(pages.pageFrom(), -6.0);
        if (!lifted) {
            pages.go(20, 3);
            pages.lift();
        }
        for (const double place : pages.rest())
            QCOMPARE(place / width, -6.0);
    }
}

void tst_DatePickerEnds::half_data()
{
    QTest::addColumn<int>("place");
    QTest::addColumn<int>("turned");
    // As in the original: a finger that has stopped leaves the nearest month, and at the half the
    // later one (flutter: widgets/page_view.dart:590-598)
    QTest::newRow("later, under") << 179 << 0;
    QTest::newRow("later, at it") << 180 << 1;
    QTest::newRow("later, over") << 181 << 1;
    QTest::newRow("earlier, under") << -179 << 0;
    QTest::newRow("earlier, at it") << -180 << 0;
    QTest::newRow("earlier, over") << -181 << -1;
}

void tst_DatePickerEnds::half()
{
    QFETCH(int, place);
    QFETCH(int, turned);
    for (const bool mirrored : { false, true }) {
        Pages pages("Android", middleMonth, mirrored);
        QVERIFY(pages.isValid());
        const int sign = place > 0 ? 1 : -1;
        pages.press();
        pages.go(sign * 20, 2);
        pages.go(sign * 20, 8);
        pages.go(place - sign * 160, 1);
        SKIP_IF_ACTIVATION_LOST(pages.scene());
        QCOMPARE(pages.place(), place);
        pages.stand();
        pages.lift();
        pages.rest();
        QCOMPARE(pages.pageFrom(), turned);
        QCOMPARE(pages.told(), turned ? 1 : 0);
    }
}

// A short slow stroke turns the month here from 20 px/s on (tabs/tabpages.cpp), where the original
// needs 188 px/s on Android and 101 on iOS and macOS with moves of 16 ms, and leaves the month
// where it is at 50 (docs/known-differences.md)
void tst_DatePickerEnds::slowStroke()
{
    for (const QByteArray platform : { "Android", "IOS", "MacOS" }) {
        // The clock is a real one: a stroke that a busy machine made another one is made again
        bool slow = false;
        for (int attempt = 0; attempt < 20 && !slow; ++attempt) {
            Pages pages(platform, middleMonth);
            QVERIFY(pages.isValid());
            pages.press();
            QElapsedTimer sinceMove;
            for (int i = 0; i < 40; ++i) {
                while (sinceMove.isValid() && sinceMove.elapsed() < 18)
                    QTest::qSleep(1);
                sinceMove.start();
                pages.go(1, 1);
            }
            const double velocity = pages.view()->property("horizontalVelocity").toDouble();
            const double place = pages.place();
            slow = sinceMove.elapsed() < 30 && velocity > 30 && velocity < 80;
            pages.lift();
            if (!slow)
                continue;
            SKIP_IF_ACTIVATION_LOST(pages.scene());
            const QByteArray said =
                    QStringLiteral("%1 px/s, at %2").arg(velocity).arg(place).toUtf8();
            qInfo("%s: %s", platform.constData(), said.constData());
            QVERIFY2(place > 15 && place < 40, said.constData());
            pages.rest();
            QVERIFY2(pages.pageFrom() == 1.0, said.constData());
            QCOMPARE(pages.told(), 1);
        }
        QVERIFY2(slow, platform.constData());
    }
}

void tst_DatePickerEnds::asTheOriginal_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<QList<int>>("finger");
    QTest::addColumn<Places>("points");
    QTest::addColumn<double>("ahead");
    QTest::addColumn<Places>("rest");

    // A finger in pixels from the left, a point every 16 ms, and the places of the original's pages
    // after each one but the press. Its pages lose the way up to the first point that is more than
    // 18 away (flutter: gestures/events.dart:2552-2562), 31 and 29 here. On macOS they lose more:
    // of the next move there is only a third of 3.5 left, 1 1/6
    // (widgets/scroll_activity.dart:372-384, widgets/scroll_physics.dart:804).
    // Ours lose 11, up to the second point that is more than Flickable's 10 away, and are `ahead`
    // by the rest.
    //
    // Then the finger stands for 960 ms and lifts, and there is a place every 16 ms with that of
    // the lift. On macOS there was one more point before, with 5/6 of a pixel, for a place in whole
    // ones. The end of the original's way is the place it rests on, at once from less than a pixel
    // away or little more (widgets/scroll_physics.dart, toleranceFor()).
    //
    // iOS goes to rest on the spring of Android and loses what macOS loses.
    QTest::newRow("back, Android")
            << QByteArray("Android")
            << QList<int> { 200, 188, 189, 186, 183, 169, 149, 131, 119, 111, 106 }
            << Places
              { 0, 0, 0, 0, 0, 20, 38, 50, 58, 63 }
            << 20.0
            << Places
              { 63, 61.63, 58.322, 53.97, 49.156, 44.256, 39.5, 35.023, 30.895, 27.144, 23.775,
                20.772, 18.112, 15.768, 13.71, 11.908, 10.335, 8.963, 7.769, 6.732, 5.831,
                5.049, 4.371, 3.783, 3.274, 2.833, 2.451, 2.121, 1.834, 1.587, 1.373, 1.187,
                1.027, 0 };
    QTest::newRow("on, Android")
            << QByteArray("Android")
            << QList<int> { 236, 224, 225, 222, 219, 207, 189, 165, 133, 99, 69, 45, 25, 7 }
            << Places
              { 0, 0, 0, 0, 0, 18, 42, 74, 108, 138, 162, 182, 200 }
            << 18.0
            << Places
              { 200, 203.479, 211.879, 222.935, 235.159, 247.604, 259.682, 271.053, 281.538,
                291.062, 299.62, 307.247, 314.001, 319.955, 325.182, 329.758, 333.753, 337.237,
                340.268, 342.903, 345.192, 347.177, 348.899, 350.392, 351.685, 352.805, 353.775,
                354.614, 355.341, 355.97, 356.514, 356.985, 357.392, 357.744, 358.049, 358.312,
                358.54, 358.738, 358.908, 360 };
    QTest::newRow("back, macOS")
            << QByteArray("MacOS")
            << QList<int> { 200, 188, 189, 186, 183, 169, 149, 131, 119, 111, 106 }
            << Places
              { 0, 0, 0, 0, 0, 1.167, 19.167, 31.167, 39.167, 44.167 }
            << 20 + 18 + 5.0 / 6
            << Places
              { 45, 43.836, 41.188, 37.895, 34.421, 31.016, 27.805, 24.845, 22.152, 19.724,
                17.546, 15.6, 13.863, 12.317, 10.942, 9.719, 8.632, 7.666, 6.808, 6.046, 5.37,
                4.769, 4.235, 3.761, 3.34, 2.966, 2.634, 2.339, 2.077, 1.844, 1.638, 1.455,
                1.292, 1.147, 1.019, 0 };
    QTest::newRow("on, macOS")
            << QByteArray("MacOS")
            << QList<int> { 236, 224, 225, 222, 219, 207, 189, 165, 133, 99, 69, 45, 25, 7 }
            << Places
              { 0, 0, 0, 0, 0, 1.167, 25.167, 57.167, 91.167, 121.167, 145.167, 165.167,
                183.167 }
            << 18 + 16 + 5.0 / 6
            << Places
              { 184, 188.553, 198.909, 211.789, 225.375, 238.693, 251.251, 262.829, 273.36,
                282.856, 291.375, 298.989, 305.779, 311.826, 317.205, 321.989, 326.239, 330.016,
                333.372, 336.352, 338.999, 341.35, 343.438, 345.292, 346.938, 348.401, 349.699,
                350.853, 351.877, 352.786, 353.594, 354.311, 354.948, 355.513, 356.016, 356.462,
                356.858, 357.21, 357.522, 357.8, 358.046, 358.265, 358.459, 358.631, 358.785,
                358.921, 360 };
}

// The gestures of a finger that turns no month and of one that turns it, against the numbers of a
// run of the original
void tst_DatePickerEnds::asTheOriginal()
{
    QFETCH(QByteArray, platform);
    QFETCH(QList<int>, finger);
    QFETCH(Places, points);
    QFETCH(double, ahead);
    QFETCH(Places, rest);
    Pages pages(platform, middleMonth);
    QVERIFY(pages.isValid());
    pages.press();
    Places places;
    for (qsizetype i = 1; i < finger.size(); ++i)
        places += pages.go(finger[i - 1] - finger[i], 1);
    SKIP_IF_ACTIVATION_LOST(pages.scene());
    for (qsizetype i = 0; i < finger.size() - 1; ++i) {
        // a place of the original's is rounded to 0.001
        if (points[i] > 0)
            QVERIFY2(std::abs(places[i] - ahead - points[i]) < 0.002, said(places).constData());
    }
    // To where the original's are let go
    pages.go(int(std::lround(rest.constFirst() - pages.place())), 1);
    QCOMPARE(pages.place(), rest.constFirst());
    pages.stand();
    pages.lift();
    const Places found = pages.rest(16, int(rest.size()));
    QVERIFY(found.size() == rest.size());
    for (qsizetype i = 0; i < rest.size() - 1; ++i) {
        // the original's is rounded to 0.001
        QVERIFY2(std::abs(found[i] - rest[i]) < 0.002,
                 qPrintable(QStringLiteral("%1 ms: %2, not %3; all: %4")
                                    .arg(i * 16).arg(found[i]).arg(rest[i])
                                    .arg(QString::fromLatin1(said(found)))));
    }
    // less than the original leaves out at its end
    QVERIFY2(std::abs(found.constLast() - rest.constLast())
                     <= std::abs(rest[rest.size() - 2] - rest.constLast()),
             said(found).constData());
    pages.rest();
    QCOMPARE(pages.place(), rest.constLast());
    QCOMPARE(pages.told(), rest.constLast() > 0 ? 1 : 0);
}

void tst_DatePickerEnds::restAsInCompose_data()
{
    QTest::addColumn<int>("at");
    QTest::addColumn<Places>("left");
    // How far Compose's DatePicker is from its month, every 16 ms from the lift on. Its months are
    // 336 apart and not 360, so what is left to go is what can be compared.
    //
    // To make the numbers again: a scene of tools/compose_reference (ScenesTest.kt, Scene.kt) with
    // material3 1.5.0 and foundation 1.12.0, motion scheme expressive, 240 x 400 at 3 pixels a dp.
    // It has a DatePicker with requiredWidth(360.dp), no title, headline, mode toggle or overscroll
    // effect, yearRange 2016..2016, January shown, and one selected day in a color of its own. A
    // finger at y 300 has a point every 16 ms, at x
    //   back: 200 188 189 186 183 169 149 131 119 111 106, January 13 selected
    //   on: 236 224 225 222 219 207 189 165 133 99 69 45 25 7, February 8 selected
    // and rests in three more points at the last x, 320 ms apart, before it lifts. Then
    // `gradlew testDebugUnitTest -PcomposeReference.only=<the scene>` and `compare_series.py
    // --write-tracks`, which reads the middle of the day in each picture, hence the thirds. At
    // rest that is at 120 for January 13 and at 24 for February 8; the numbers are the ways to
    // there, without the first picture, which shows the place of the lift a second time.
    QTest::newRow("back") << 78
                          << Places
                              { 78, 67.33, 49.33, 33.33, 21.33, 13.33, 8, 5, 3, 1.67, 1, 0.67,
                                0.33, 0.33, 0, 0, 0, 0 };
    QTest::newRow("on") << 237
                        << Places
                            { 123, 106.33, 78, 52.67, 34, 21, 12.67, 7.67, 4.33, 2.67, 1.67, 1,
                              0.33, 0.33, 0, 0, 0, 0 };
}

// With Material 3 Expressive the months come to rest by the default effects spring, as in Compose
// (DatePicker.kt:767, 781), which alone has something of that level for them
void tst_DatePickerEnds::restAsInCompose()
{
    QFETCH(int, at);
    QFETCH(Places, left);
    Pages pages("Android", middleMonth, false, "Material3Expressive");
    QVERIFY(pages.isValid());
    pages.press();
    pages.go(12, 2);
    pages.go(at - int(std::lround(pages.place())), 1);
    SKIP_IF_ACTIVATION_LOST(pages.scene());
    QCOMPARE(pages.place(), at);
    pages.stand();
    pages.lift();
    const Places found = pages.rest(16, int(left.size()));
    const int goal = at > width / 2 ? width : 0;
    for (qsizetype i = 0; i < left.size(); ++i) {
        // a third of a pixel is one of the pictures the numbers are from
        QVERIFY2(std::abs(std::abs(goal - found[i]) - left[i]) < 0.34, said(found).constData());
    }
    pages.rest();
    QCOMPARE(pages.place(), goal);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_DatePickerEnds>(argc, argv);
}

#include "tst_datepickerends.moc"
