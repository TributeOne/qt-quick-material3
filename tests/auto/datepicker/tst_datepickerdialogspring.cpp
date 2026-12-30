// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"
#include "../spring/dampedspring.h"

#include <QtCore/QDateTime>
#include <QtCore/QRegularExpression>
#include <QtQml/QQmlExpression>
#include <QtTest/QTest>
#include <QtQml/QQmlListReference>
#include <QtGui/QPointingDevice>
#include <QtQuick/QQuickWindow>

#include <algorithm>

using namespace Qt::StringLiterals;

// A DatePickerDialog that changes between the calendar and the field with Material 3 Expressive, at
// moments of the test's own clock (ink/steppedscene.h): where its parts are and what answers. The
// numbers are Compose's (compose material3 1.5.0: DatePicker.kt:1472-1535); the ways themselves
// are in tst_datepickerslide.cpp and in dialog/tst_dialogsizemotion.cpp.
class tst_DatePickerDialogSpring : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void toTheField_data();
    void toTheField();
    void toTheCalendar();
    void headerStays();
    void mirrored();
    void lowWindow();
    void safeArea_data();
    void safeArea();
    void windowBecomesHigher();
    void sizeOfTheApp_data();
    void sizeOfTheApp();
    void cutAtTheMargins();
    void turnedOnTheWay();
    void levelOnTheWay();
    void hiddenWindow();
    void shownAgain_data();
    void shownAgain();
    void hiddenOnTheWay_data();
    void hiddenOnTheWay();
    void looksOfTheOneThatGoes();
    void theOneThatGoesAnswersNothing();
    void fieldThatGoesAnswersNothing();
    void pressHeldOnTheOneThatGoes_data();
    void pressHeldOnTheOneThatGoes();
    void handlersOfTheApp_data();
    void handlersOfTheApp();
    void boundToThePartOfTheMode();
    void pageGoesWhileTold_data();
    void pageGoesWhileTold();
    void partsAreTheNewOnes();
    void anewWhereItComesBack();
    void focusOfTheField();
    void closedOnTheWay_data();
    void closedOnTheWay();
    void material3();
};

namespace {

// compose material3 1.5.0: tokens/ExpressiveMotionTokens.kt:22-29, StandardMotionTokens.kt:20-27
constexpr Spring expressiveSpatial { 380.0, 0.8 };
constexpr Spring defaultEffects { 1600.0, 1.0 };
constexpr Spring fastEffects { 3800.0, 1.0 };

QByteArray page(const char *mode, const char *more = "",
                const char *size = "width: 400; height: 700")
{
    return QByteArray("Item { id: root; ") + size
            + "\nproperty int accepted: 0; property bool once: false\n"
              "property int level: Theme.Material3Expressive\n"
              "function begin() { dialog.initialEntryMode = DatePickerDialog.Input }\n"
              "function openDialog() { dialog.open() }\n"
              "function mirror() { root.Window.window.LayoutMirroring.enabled = true\n"
              "root.Window.window.LayoutMirroring.childrenInherit = true }\n"
              "function change() { dialog.toggleEntryMode() }\n"
              "function confirm() { dialog.confirm() }\n"
              "function dayOf(calendar: QtObject, day: int): QtObject {\n"
              "return (calendar as CalendarDatePicker).dayItem(new Date(2016, 0, day)) }\n"
              "function write(text) { dialog.inputField.text = text }\n"
              "DatePickerDialog { id: dialog; objectName: \"dialog\"\n"
              "Theme.styleVariant: root.level; Theme.platform: Theme.MacOS\n"
              "locale: Qt.locale(\"en_US\"); onAccepted: ++root.accepted\n"
              "firstDate: new Date(2016, 0, 1); lastDate: new Date(2016, 11, 31)\n"
              "initialDate: new Date(2016, 0, 15)\n"
              "initialEntryMode: DatePickerDialog."
            + mode + "\n" + more + " } }";
}

// The dialog open and at rest
struct Opened
{
    explicit Opened(const QByteArray &source, bool mirrored = false) : scene(source)
    {
        if (!scene.isValid())
            return;
        dialog = scene.find<QObject>(u"dialog"_s);
        if (mirrored)
            QMetaObject::invokeMethod(scene.root(), "mirror");
        QMetaObject::invokeMethod(scene.root(), "openDialog");
        scene.step(0);
        scene.step(400);
        // The buttons are laid out and the months are made for the first drawn frame, and the
        // window draws one by itself only as real time passes
        scene.frame();
    }

    QQuickItem *part(const char *name) const
    {
        return dialog->property(name).value<QQuickItem *>();
    }
    // What holds the calendar or the field, which has its size
    QQuickItem *holder(const char *name) const
    {
        const QQuickItem *item = part(name);
        return item ? item->parentItem() : nullptr;
    }
    // The box of the two contents
    QQuickItem *box(const QQuickItem *holder) const { return mover(holder)->parentItem(); }
    // What moves and fades: the holder itself, or an item around it
    QQuickItem *mover(const QQuickItem *holder) const
    {
        // what holds the contents and the header, which the line is in
        const QQuickItem *body = part("dividerItem")->parentItem();
        while (!body->isAncestorOf(holder))
            body = body->parentItem();
        const QQuickItem *item = holder;
        while (item->parentItem()->parentItem() != body)
            item = item->parentItem();
        return const_cast<QQuickItem *>(item);
    }
    QPointF place(const QQuickItem *holder) const
    {
        return holder->mapToItem(box(holder), QPointF());
    }
    double opacity(const QQuickItem *holder) const { return mover(holder)->opacity(); }
    void change()
    {
        QMetaObject::invokeMethod(scene.root(), "change");
        scene.step(0);
    }
    void resize(int width, int height)
    {
        scene.root()->window()->resize(width, height);
        scene.step(0);
    }
    // A day of January 2016
    QQuickItem *day(QObject *calendar, int number) const
    {
        QObject *item = nullptr;
        QMetaObject::invokeMethod(scene.root(), "dayOf", Q_RETURN_ARG(QObject *, item),
                                  Q_ARG(QObject *, calendar), Q_ARG(int, number));
        return qobject_cast<QQuickItem *>(item);
    }
    QPoint middle(const QQuickItem *item) const
    {
        return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
    }
    QDate chosen() const
    {
        return dialog->property("selectedDate").toDateTime().toLocalTime().date();
    }
    double height() const { return dialog->property("height").toDouble(); }
    double width() const { return dialog->property("width").toDouble(); }

    SteppedScene scene;
    QObject *dialog = nullptr;
};

// What a calendar has chosen itself, whether the dialog listens or not
QDate ownDate(const QQuickItem *calendar)
{
    return calendar->property("selectedDate").toDateTime().toLocalTime().date();
}

} // namespace

#define OPEN(...)                                                                                \
    Opened open(__VA_ARGS__);                                                                    \
    QVERIFY2(open.scene.isValid(), "the page does not load");                                    \
    QVERIFY(open.dialog->property("opened").toBool())

#define NEAR(actual, wanted, what)                                                               \
    QVERIFY2(qAbs((actual) - (wanted)) <= 0.1,                                                   \
             qPrintable(u"%1 is %2, not %3"_s.arg(QLatin1String(what)).arg(actual).arg(wanted)))

void tst_DatePickerDialogSpring::init()
{
    QTest::failOnWarning(QRegularExpression(
            u"TypeError|ReferenceError|Binding loop|invalid context|Unable to|Cannot set"_s));
}

void tst_DatePickerDialogSpring::toTheField_data()
{
    QTest::addColumn<QByteArray>("size");
    QTest::addColumn<QSizeF>("from");
    QTest::addColumn<QSizeF>("to");
    QTest::addColumn<double>("room"); // of the field, above the buttons

    QTest::newRow("upright") << QByteArray("width: 400; height: 700") << QSizeF(360, 568)
                             << QSizeF(328, 270) << 98.0;
    // Compose has one layout; the wide one of the original goes by the same numbers
    QTest::newRow("wide") << QByteArray("width: 700; height: 400") << QSizeF(496, 346)
                          << QSizeF(496, 160) << 108.0;
}

void tst_DatePickerDialogSpring::toTheField()
{
    QFETCH(QByteArray, size);
    QFETCH(QSizeF, from);
    QFETCH(QSizeF, to);
    QFETCH(double, room);

    OPEN(page("Calendar", "", size.constData()));
    const QPointer<QQuickItem> month = open.holder("calendarPicker");
    QVERIFY(month);
    const QSizeF monthSize(month->width(), month->height());
    open.change();
    const QQuickItem *entry = open.holder("inputField");
    QVERIFY(entry);
    QVERIFY(month);
    QVERIFY(open.mover(entry)->z() > open.mover(month)->z());
    const double rest = (room - entry->height()) / 2;
    int now = 0;
    for (const int time : { 0, 24, 72, 160, 240 }) {
        open.scene.step(time - now);
        now = time;
        const double seconds = time / 1000.0;
        const double share = expressiveSpatial.at(seconds, 0.0, 1.0).first;
        NEAR(open.height(), from.height() + (to.height() - from.height()) * share, "height");
        NEAR(open.width(), from.width() + (to.width() - from.width()) * share, "width");
        NEAR(open.place(entry).y(), rest + room * (1.0 - share), "field");
        NEAR(open.place(month).y(), -48.0 * share, "calendar");
        QVERIFY(qAbs(open.opacity(entry) - defaultEffects.at(seconds, 0.0, 1.0).first) < 0.001);
        QVERIFY(qAbs(open.opacity(month) - fastEffects.at(seconds, 1.0, 0.0).first) < 0.001);
        // the one that goes keeps its own size, and nothing lies over the buttons
        NEAR(month->width(), monthSize.width(), "width of the calendar");
        NEAR(month->height(), monthSize.height(), "height of the calendar");
        QVERIFY(open.box(month)->clip());
    }
    QVERIFY(open.height() < to.height());
    open.scene.step(1500);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    NEAR(open.height(), to.height(), "height");
    NEAR(open.place(entry).y(), rest, "field");
    QCOMPARE(open.opacity(entry), 1.0);
    QVERIFY(!open.box(entry)->clip());
    // the holder stays, and is empty
    QVERIFY(month->childItems().isEmpty());
}

void tst_DatePickerDialogSpring::toTheCalendar()
{
    OPEN(page("Input"));
    const QQuickItem *entry = open.holder("inputField");
    QVERIFY(entry);
    const double rest = open.place(entry).y();
    const double width = entry->width();
    open.change();
    const QQuickItem *month = open.holder("calendarPicker");
    QVERIFY(month);
    QVERIFY(open.mover(month)->z() > open.mover(entry)->z());
    int now = 0;
    for (const int time : { 0, 24, 72, 160, 240 }) {
        open.scene.step(time - now);
        now = time;
        const double seconds = time / 1000.0;
        const double share = expressiveSpatial.at(seconds, 0.0, 1.0).first;
        NEAR(open.height(), 270.0 + 298.0 * share, "height");
        NEAR(open.place(entry).y(), rest + 98.0 * share, "field");
        NEAR(entry->width(), width, "width of the field");
        NEAR(open.place(month).y(), -48.0 * (1.0 - share), "calendar");
        NEAR(month->width(), 360.0, "width of the calendar");
        QVERIFY(qAbs(open.opacity(month) - defaultEffects.at(seconds, 0.0, 1.0).first) < 0.001);
        QVERIFY(qAbs(open.opacity(entry) - fastEffects.at(seconds, 1.0, 0.0).first) < 0.001);
    }
    open.scene.step(1500);
    NEAR(open.height(), 568.0, "height");
    NEAR(open.place(month).y(), 0.0, "calendar");
}

// The spring makes the dialog lower than 270 for a moment, below which the header goes
// (date_picker.dart:825-834)
void tst_DatePickerDialogSpring::headerStays()
{
    OPEN(page("Calendar"));
    open.change();
    bool lower = false;
    for (int time = 0; time < 600; time += 8) {
        open.scene.step(8);
        lower = lower || open.height() < 270.0;
        QVERIFY(open.part("helpItem")->isVisible());
        QVERIFY(open.part("confirmButton")->isVisible());
        NEAR(open.part("dividerItem")->y(), 119.0, "line");
    }
    QVERIFY(lower);
}

void tst_DatePickerDialogSpring::mirrored()
{
    OPEN(page("Calendar"), true);
    QVERIFY(open.dialog->property("mirrored").toBool());
    const QPointer<QQuickItem> month = open.holder("calendarPicker");
    QVERIFY(month);
    open.change();
    open.scene.step(72);
    const QQuickItem *entry = open.holder("inputField");
    QVERIFY(entry);
    // both at the right edge
    NEAR(open.place(month).x() + month->width(), open.box(month)->width(), "calendar");
    NEAR(open.place(entry).x() + entry->width() + 24.0, open.box(entry)->width(), "field");
}

// The window is lower than the dialog wants to be, which then has the height of the window
void tst_DatePickerDialogSpring::lowWindow()
{
    OPEN(page("Input", "landscape: false", "width: 400; height: 500"));
    open.change();
    for (int time = 0; time < 600; time += 8) {
        open.scene.step(8);
        const QQuickItem *month = open.holder("calendarPicker");
        QVERIFY(month);
        // from the first moment on it has the room there will be
        NEAR(month->height(), 452.0 - 120.0 - 52.0, "calendar that comes");
        QVERIFY(open.height() <= 452.01);
        QVERIFY(open.part("confirmButton")->isVisible());
    }
    NEAR(open.height(), 452.0, "height");
    const QQuickItem *month = open.holder("calendarPicker");
    NEAR(month->height(), 452.0 - 120.0 - 52.0, "calendar");
    open.change();
    int now = 0;
    for (const int time : { 24, 64, 96 }) {
        open.scene.step(time - now);
        now = time;
        const double wanted = expressiveSpatial.at(time / 1000.0, 568.0, 270.0).first;
        NEAR(open.height(), std::min(452.0, wanted), "height");
        NEAR(month->height(), 452.0 - 120.0 - 52.0, "calendar that goes");
    }
    QVERIFY(open.height() < 452.0);
}

// The room at rest in a window with a notch and a home indicator: the safe area, or without it all
// of the window
void tst_DatePickerDialogSpring::safeArea_data()
{
    QTest::addColumn<bool>("safe");
    QTest::addColumn<double>("height");
    QTest::newRow("safe area") << true << 640.0 - 48.0 - 100.0;
    QTest::newRow("all of the window") << false << 568.0;
}

void tst_DatePickerDialogSpring::safeArea()
{
    QFETCH(bool, safe);
    QFETCH(double, height);

    OPEN(page("Input", safe ? "landscape: false" : "landscape: false; useSafeArea: false",
              "width: 400; height: 640"));
    // the item of the dialog lies in the overlay
    QQmlExpression margins(qmlContext(open.dialog), open.dialog,
                           u"contentItem.parent.parent.SafeArea.additionalMargins.top = 60;"
                           "contentItem.parent.parent.SafeArea.additionalMargins.bottom = 40"_s);
    margins.evaluate();
    QVERIFY2(!margins.hasError(), qPrintable(margins.error().toString()));
    open.scene.step(0);
    // the header has 120 and the buttons 52; the calendar is not higher than its rows
    const double room = std::min(height - 120.0 - 52.0, 52.0 + 7 * 48.0);
    open.change();
    for (const int time : { 0, 24, 80, 1500 }) {
        open.scene.step(time);
        const QQuickItem *month = open.holder("calendarPicker");
        QVERIFY(month);
        NEAR(month->height(), room, "calendar");
    }
    NEAR(open.height(), height, "height");
}

// The same dialog in a window that has become higher meanwhile
void tst_DatePickerDialogSpring::windowBecomesHigher()
{
    OPEN(page("Calendar", "landscape: false", "width: 400; height: 500"));
    open.change();
    open.scene.step(1500);
    open.resize(400, 700);
    open.change();
    for (const int time : { 0, 24, 80, 1500 }) {
        open.scene.step(time);
        const QQuickItem *month = open.holder("calendarPicker");
        QVERIFY(month);
        NEAR(month->height(), 52.0 + 7 * 48.0, "calendar");
    }
    NEAR(open.height(), 568.0, "height");
}

void tst_DatePickerDialogSpring::sizeOfTheApp_data()
{
    QTest::addColumn<QByteArray>("size");
    QTest::addColumn<QSizeF>("room"); // of the contents
    QTest::newRow("height") << QByteArray("height: 600") << QSizeF(0, 428);
    QTest::newRow("width") << QByteArray("width: 500") << QSizeF(500, 0);
    QTest::newRow("both") << QByteArray("width: 340; height: 500") << QSizeF(340, 328);
}

// An app that sets a size has a dialog of that size: nothing jumps at the begin or the end
void tst_DatePickerDialogSpring::sizeOfTheApp()
{
    QFETCH(QByteArray, size);
    QFETCH(QSizeF, room);

    for (const bool toField : { true, false }) {
        OPEN(page(toField ? "Calendar" : "Input", ("landscape: false; " + size).constData(),
                  "width: 700; height: 720"));
        const double calendarWidth = room.width() > 0 ? room.width() : 360.0;
        const double fieldWidth = room.width() > 0 ? room.width() : 328.0;
        const double calendarHeight = room.height() > 0 ? std::min(room.height(), 388.0) : 388.0;
        const double fieldRoom = room.height() > 0 ? room.height() : 98.0;
        const QPointer<QQuickItem> first =
                open.holder(toField ? "calendarPicker" : "inputField");
        QVERIFY(first);
        open.change();
        const QPointer<QQuickItem> second =
                open.holder(toField ? "inputField" : "calendarPicker");
        QVERIFY(second);
        const QQuickItem *month = toField ? first : second;
        const QQuickItem *entry = toField ? second : first;
        const double rest = (fieldRoom - entry->height()) / 2;
        int now = 0;
        for (const int time : { 0, 24, 96, 240, 1500 }) {
            open.scene.step(time - now);
            now = time;
            const double share =
                    time == 1500 ? 1.0 : expressiveSpatial.at(time / 1000.0, 0.0, 1.0).first;
            const bool ended = time == 1500;
            if (!ended || !toField) {
                NEAR(month->width(), calendarWidth, "width of the calendar");
                NEAR(month->height(), calendarHeight, "height of the calendar");
                NEAR(open.place(month).y(), -48.0 * (toField ? share : 1.0 - share), "calendar");
            }
            if (!ended || toField) {
                NEAR(entry->width(), fieldWidth - 48.0, "width of the field");
                NEAR(open.place(entry).y(), rest + fieldRoom * (toField ? 1.0 - share : share),
                     "field");
            }
        }
    }
}

// An app that gives the dialog margins: Qt cuts it at them, which is no size of the app
void tst_DatePickerDialogSpring::cutAtTheMargins()
{
    OPEN(page("Input", "landscape: false; margins: 60", "width: 500; height: 500"));
    for (const int time : { 0, 24, 240, 1500 }) {
        if (time == 0)
            open.change();
        open.scene.step(time);
        const QQuickItem *month = open.holder("calendarPicker");
        QVERIFY(month);
        NEAR(month->height(), 380.0 - 172.0, "calendar that comes");
    }
    NEAR(open.height(), 380.0, "height");
    open.change();
    const QQuickItem *entry = open.holder("inputField");
    QVERIFY(entry);
    const double rest = (98.0 - entry->height()) / 2;
    int now = 0;
    for (const int time : { 0, 24, 96 }) {
        open.scene.step(time - now);
        now = time;
        const double share = expressiveSpatial.at(time / 1000.0, 0.0, 1.0).first;
        NEAR(open.place(entry).y(), rest + 98.0 * (1.0 - share), "field");
    }
    open.scene.step(1500);
    NEAR(open.height(), 270.0, "height");
    NEAR(open.place(entry).y(), rest, "field");
}

// The window is turned while the two still move: they have the room of the other form at once, and
// the size goes there in its 200 ms
void tst_DatePickerDialogSpring::turnedOnTheWay()
{
    OPEN(page("Calendar"));
    const QPointer<QQuickItem> month = open.holder("calendarPicker");
    open.change();
    open.scene.step(48);
    const double height = open.height();
    open.resize(700, 400);
    QVERIFY(open.dialog->property("landscape").toBool());
    // it goes on from where it is, as far as the lower window has room
    NEAR(open.height(), std::min(height, 400.0 - 48.0), "height");
    const QQuickItem *entry = open.holder("inputField");
    QVERIFY(entry && month);
    int now = 48;
    for (const int time : { 48, 72, 120 }) {
        open.scene.step(time - now);
        now = time;
        const double share = expressiveSpatial.at(time / 1000.0, 0.0, 1.0).first;
        NEAR(month->width(), 496.0 - 152.0, "width of the calendar");
        NEAR(month->height(), 346.0 - 52.0, "height of the calendar");
        NEAR(entry->width(), 496.0 - 152.0 - 48.0, "width of the field");
        NEAR(open.place(entry).y(), (108.0 - entry->height()) / 2 + 108.0 * (1.0 - share), "field");
    }
    open.scene.step(128);
    NEAR(open.height(), 160.0, "height");
    open.scene.step(1500);
    NEAR(open.place(entry).y(), (108.0 - entry->height()) / 2, "field");
}

// The level becomes Material 3 on the way, and the button is pressed again: a change of Material 3
void tst_DatePickerDialogSpring::levelOnTheWay()
{
    OPEN(page("Calendar"));
    open.change();
    const QPointer<QQuickItem> field = open.part("inputField");
    open.scene.step(40);
    QVERIFY(field);
    open.scene.root()->setProperty("level", 0);
    const double height = open.height();
    open.change();
    const QQuickItem *month = open.holder("calendarPicker");
    QVERIFY(month);
    QCOMPARE(open.opacity(month), 1.0);
    NEAR(open.place(month).y(), 0.0, "calendar");
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!field);
    NEAR(open.height(), height, "height");
    // and in the room of the moment, as in every change of Material 3
    NEAR(month->width(), open.width(), "width of the calendar");
    QVERIFY(open.width() < 359.0);
    open.scene.step(100);
    NEAR(month->width(), open.width(), "width of the calendar");
    open.scene.step(96);
    QVERIFY(open.height() < 567.9);
    open.scene.step(4);
    NEAR(open.height(), 568.0, "height");
}

// Nobody sees the window: the contents have no way, and what comes is there
void tst_DatePickerDialogSpring::hiddenWindow()
{
    OPEN(page("Calendar"));
    open.scene.root()->window()->hide();
    QTRY_VERIFY(!open.scene.root()->window()->isExposed());
    open.change();
    const QQuickItem *entry = open.holder("inputField");
    QVERIFY(entry);
    QCOMPARE(open.opacity(entry), 1.0);
    open.scene.step(1500);
    NEAR(open.height(), 270.0, "height");
    NEAR(open.place(entry).y(), (98.0 - entry->height()) / 2, "field");
}

void tst_DatePickerDialogSpring::shownAgain_data()
{
    QTest::addColumn<bool>("toField");
    QTest::newRow("to the field") << true;
    QTest::newRow("to the calendar") << false;
}

// The window is seen again before the springs would rest: the change is over, for the size too. A
// spring of the size alone goes below 270 without the header, and the field jumps.
void tst_DatePickerDialogSpring::shownAgain()
{
    QFETCH(bool, toField);

    OPEN(page(toField ? "Calendar" : "Input"));
    QQuickWindow *window = open.scene.root()->window();
    window->hide();
    QTRY_VERIFY(!window->isExposed());
    open.change();
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    open.scene.frame();
    const QQuickItem *in = open.holder(toField ? "inputField" : "calendarPicker");
    QVERIFY(in);
    const double rest = toField ? (98.0 - in->height()) / 2 : 0.0;
    for (int time = 0; time <= 608; time += 16) {
        NEAR(open.height(), toField ? 270.0 : 568.0, "height");
        NEAR(open.width(), toField ? 328.0 : 360.0, "width");
        NEAR(open.place(in).y(), rest, "content");
        QCOMPARE(open.opacity(in), 1.0);
        QVERIFY(open.part("helpItem")->isVisible());
        open.scene.step(16);
    }
}

void tst_DatePickerDialogSpring::hiddenOnTheWay_data()
{
    shownAgain_data();
}

// A change that was seen goes on while the window is hidden, as if it were not: seen again, all of
// it is where the springs are by then
void tst_DatePickerDialogSpring::hiddenOnTheWay()
{
    QFETCH(bool, toField);

    OPEN(page(toField ? "Calendar" : "Input"));
    QQuickWindow *window = open.scene.root()->window();
    open.change();
    const QQuickItem *in = open.holder(toField ? "inputField" : "calendarPicker");
    QVERIFY(in);
    const double rest = toField ? (98.0 - in->height()) / 2 : 0.0;
    const double away = toField ? 98.0 : -48.0;
    int now = 0;
    for (const int time : { 24, 40, 56, 80, 160, 240, 288, 400 }) {
        open.scene.step(time - now);
        now = time;
        if (time == 40) {
            window->hide();
            QTRY_VERIFY(!window->isExposed());
        } else if (time == 80) {
            window->show();
            QVERIFY(QTest::qWaitForWindowExposed(window));
            open.scene.frame();
        }
        const double seconds = time / 1000.0;
        const double share = expressiveSpatial.at(seconds, 0.0, 1.0).first;
        NEAR(open.height(), toField ? 568.0 - 298.0 * share : 270.0 + 298.0 * share, "height");
        NEAR(open.place(in).y(), rest + away * (1.0 - share), "content");
        QVERIFY(qAbs(open.opacity(in) - defaultEffects.at(seconds, 0.0, 1.0).first) < 0.001);
        QVERIFY(open.part("helpItem")->isVisible());
    }
    open.scene.step(1500);
    NEAR(open.height(), toField ? 270.0 : 568.0, "height");
    NEAR(open.place(in).y(), rest, "content");
}

// It keeps the looks it has
void tst_DatePickerDialogSpring::looksOfTheOneThatGoes()
{
    OPEN(page("Input"));
    const QPointer<QQuickItem> field = open.part("inputField");
    const QColor text = field->property("color").value<QColor>();
    QVERIFY(text.isValid());
    open.change();
    open.scene.step(24);
    QVERIFY(field);
    QVERIFY(field->isEnabled());
    QCOMPARE(field->property("color").value<QColor>(), text);
    const QPointer<QQuickItem> calendar = open.part("calendarPicker");
    open.scene.step(1500);
    auto *arrow = calendar->property("nextButton").value<QQuickItem *>();
    QVERIFY(arrow && arrow->isEnabled());
    open.change();
    open.scene.step(24);
    QVERIFY(calendar);
    QVERIFY(arrow->isEnabled());
}

void tst_DatePickerDialogSpring::theOneThatGoesAnswersNothing()
{
    OPEN(page("Calendar"));
    const QPointer<QQuickItem> calendar = open.part("calendarPicker");
    QVERIFY(calendar);
    QQuickItem *day = open.day(calendar, 20);
    QVERIFY(day);
    QQuickWindow *window = open.scene.root()->window();
    // the press reaches a day
    QTest::mouseClick(window, Qt::LeftButton, {}, open.middle(day));
    QCOMPARE(open.chosen(), QDate(2016, 1, 20));
    day = open.day(calendar, 21);
    QVERIFY(day);
    open.change();
    open.scene.step(8);
    QVERIFY(calendar);
    QCOMPARE(open.part("calendarPicker"), nullptr);
    QVERIFY(open.opacity(calendar->parentItem()) > 0.5);
    QTest::mouseClick(window, Qt::LeftButton, {}, open.middle(day));
    QVERIFY(calendar);
    QCOMPARE(ownDate(calendar), QDate(2016, 1, 20));
    QCOMPARE(open.chosen(), QDate(2016, 1, 20));
    // nor does the Tab key come to it
    for (int i = 0; i < 6; ++i) {
        QTest::keyClick(window, Qt::Key_Tab);
        QVERIFY(calendar);
        QVERIFY(window->activeFocusItem());
        QVERIFY(!calendar->isAncestorOf(window->activeFocusItem()));
    }
    // OK takes what is in the field
    QVERIFY(QMetaObject::invokeMethod(open.scene.root(), "write",
                                      Q_ARG(QVariant, u"3/9/2016"_s)));
    QVERIFY(QMetaObject::invokeMethod(open.scene.root(), "confirm"));
    QCOMPARE(open.scene.root()->property("accepted").toInt(), 1);
    QCOMPARE(open.chosen(), QDate(2016, 3, 9));
}

// Pressed on the way to the calendar, the field does not get the focus back
void tst_DatePickerDialogSpring::fieldThatGoesAnswersNothing()
{
    OPEN(page("Input"));
    const QPointer<QQuickItem> field = open.part("inputField");
    QVERIFY(field->hasActiveFocus());
    open.change();
    open.scene.step(8);
    QVERIFY(field);
    QVERIFY(!field->hasActiveFocus());
    QVERIFY(open.dialog->property("activeFocus").toBool());
    // the Tab key does not come back to it, in either direction
    for (const Qt::KeyboardModifiers modifiers : { Qt::NoModifier, Qt::ShiftModifier }) {
        for (int i = 0; i < 8; ++i) {
            QTest::keyClick(open.scene.root()->window(), Qt::Key_Tab, modifiers);
            QVERIFY(field);
            QVERIFY(!field->hasActiveFocus());
        }
    }
    // above the calendar that comes lies nothing: it would be pressed itself
    open.mover(open.holder("calendarPicker"))->setVisible(false);
    QTest::mouseClick(open.scene.root()->window(), Qt::LeftButton, {}, open.middle(field));
    QVERIFY(field);
    QVERIFY(!field->hasActiveFocus());
}

void tst_DatePickerDialogSpring::pressHeldOnTheOneThatGoes_data()
{
    QTest::addColumn<bool>("finger");
    QTest::newRow("mouse") << false;
    QTest::newRow("finger") << true;
}

void tst_DatePickerDialogSpring::pressHeldOnTheOneThatGoes()
{
    QFETCH(bool, finger);

    OPEN(page("Calendar"));
    const QPointer<QQuickItem> calendar = open.part("calendarPicker");
    const QPointer<QQuickItem> day = open.day(calendar, 20);
    QVERIFY(day);
    QQuickWindow *window = open.scene.root()->window();
    const QPoint at = open.middle(day);
    static QPointingDevice *const touch = QTest::createTouchDevice();
    if (finger)
        QTest::touchEvent(window, touch).press(1, at, window);
    else
        QTest::mousePress(window, Qt::LeftButton, {}, at);
    QVERIFY(day->property("pressed").toBool());
    open.change();
    QVERIFY(day);
    QVERIFY(!day->property("pressed").toBool());
    open.scene.step(8);
    if (finger)
        QTest::touchEvent(window, touch).release(1, at, window);
    else
        QTest::mouseRelease(window, Qt::LeftButton, {}, at);
    QCOMPARE(open.chosen(), QDate(2016, 1, 15));
}

void tst_DatePickerDialogSpring::handlersOfTheApp_data()
{
    QTest::addColumn<QByteArray>("handler");
    QTest::addColumn<QByteArray>("end"); // the mode, or closed
    QTest::addColumn<double>("height");

    const struct
    {
        const char *name;
        const char *signal;
    } signalsOfTheDialog[] = {
        { "entryMode", "onEntryModeChanged" },
        { "calendarPicker", "onCalendarPickerChanged" },
        { "inputField", "onInputFieldChanged" },
        { "height", "onHeightChanged" },
        { "changed", "onDatePickerModeChanged" },
    };
    const struct
    {
        const char *name;
        const char *does;
        const char *end;
        double height;
    } doings[] = {
        { "back", "dialog.toggleEntryMode()", "calendar", 568.0 },
        { "closes", "dialog.close()", "closed", 568.0 },
        { "opens anew", "{ dialog.close(); dialog.open() }", "calendar", 568.0 },
    };
    for (const auto &told : signalsOfTheDialog) {
        for (const auto &doing : doings) {
            // the height is told while the dialog's own binding of it is evaluated
            if (QByteArray(told.name) == "height" && QByteArray(doing.name) == "opens anew")
                continue;
            QTest::addRow("%s: %s", told.name, doing.name)
                    << QByteArray(told.signal) + ": if (root.once) { root.once = false; "
                            + doing.does + " }"
                    << QByteArray(doing.end) << doing.height;
        }
    }
}

// The app does something in the middle of the change or of the motion
void tst_DatePickerDialogSpring::handlersOfTheApp()
{
    QFETCH(QByteArray, handler);
    QFETCH(QByteArray, end);
    QFETCH(double, height);

    OPEN(page("Calendar", ("exit: null; " + handler).constData()));
    open.scene.root()->setProperty("once", true);
    open.change();
    for (int time = 0; time < 1600; time += 16)
        open.scene.step(16);
    QVERIFY(!open.scene.root()->property("once").toBool());
    QCOMPARE(open.dialog->property("visible").toBool(), end != "closed");
    // a dialog that was closed in the middle begins anew
    if (end == "closed") {
        QVERIFY(QMetaObject::invokeMethod(open.scene.root(), "openDialog"));
        open.scene.step(0);
        NEAR(open.height(), height, "height");
        QVERIFY(!open.box(open.holder("calendarPicker"))->clip());
        open.scene.step(400);
    }
    QCOMPARE(open.dialog->property("entryMode").toInt(), 0);
    const QQuickItem *month = open.holder("calendarPicker");
    QVERIFY(month);
    QCOMPARE(open.part("inputField"), nullptr);
    QCOMPARE(open.opacity(month), 1.0);
    NEAR(open.place(month).y(), 0.0, "calendar");
    NEAR(open.height(), height, "height");
    // the size of a window that is turned later goes in its 200 ms
    open.resize(700, 400);
    open.scene.step(196);
    QVERIFY(open.height() > 346.1);
    open.scene.step(4);
    NEAR(open.height(), 346.0, "height");
}

// Whenever the app is told, the part of the mode is there: init() fails on the TypeError of a
// binding that finds none
void tst_DatePickerDialogSpring::boundToThePartOfTheMode()
{
    OPEN(page("Calendar", "property bool reads: false; property int seen: 0\n"
                          "property var date: !reads ? null : entryMode === "
                          "DatePickerDialog.Calendar ? calendarPicker.selectedDate "
                          ": inputField.text\n"
                          "onDateChanged: ++seen"));
    // the binding has told of its first value, null, as the page was made
    open.dialog->setProperty("seen", 0);
    open.dialog->setProperty("reads", true);
    QCOMPARE(open.dialog->property("date").toDateTime().toLocalTime().date(),
             QDate(2016, 1, 15));
    for (int i = 0; i < 2; ++i) {
        open.change();
        QCOMPARE(open.dialog->property("date").toString(), u"01/15/2016"_s);
        QCOMPARE(open.part("calendarPicker"), nullptr);
        open.scene.step(40);
        open.change();
        QCOMPARE(open.dialog->property("date").toDateTime().toLocalTime().date(),
                 QDate(2016, 1, 15));
        QCOMPARE(open.part("inputField"), nullptr);
        open.scene.step(i == 0 ? 40 : 1500);
    }
    QCOMPARE(open.dialog->property("seen").toInt(), 5);
    open.dialog->setProperty("reads", false);
}

void tst_DatePickerDialogSpring::pageGoesWhileTold_data()
{
    QTest::addColumn<QByteArray>("signal");
    QTest::newRow("calendarPicker") << QByteArray("onCalendarPickerChanged");
    QTest::newRow("inputField") << QByteArray("onInputFieldChanged");
    QTest::newRow("entryMode") << QByteArray("onEntryModeChanged");
}

// The app takes the page with the dialog away as soon as it hears of the change
void tst_DatePickerDialogSpring::pageGoesWhileTold()
{
    QFETCH(QByteArray, signal);

    SteppedScene scene("Item { id: root; width: 400; height: 700; property bool goes: false\n"
                       "Loader { id: holder; sourceComponent: Item {\n"
                       "DatePickerDialog { objectName: \"dialog\"\n"
                       "Theme.styleVariant: Theme.Material3Expressive\n"
                       "Theme.platform: Theme.MacOS\n"
                       "firstDate: new Date(2016, 0, 1); lastDate: new Date(2016, 11, 31)\n"
                       "initialDate: new Date(2016, 0, 15)\n"
                       + signal + ": if (root.goes) holder.active = false } } } }");
    QVERIFY2(scene.isValid(), "the page does not load");
    const QPointer<QObject> dialog = scene.find<QObject>(u"dialog"_s);
    QVERIFY(dialog);
    QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
    scene.step(0);
    scene.step(400);
    QVERIFY(dialog->property("opened").toBool());
    scene.root()->setProperty("goes", true);
    QVERIFY(QMetaObject::invokeMethod(dialog, "toggleEntryMode"));
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    scene.step(0);
    QVERIFY(!dialog);
    scene.step(400);
}

// The parts are never those that go, whenever the app is told of them
void tst_DatePickerDialogSpring::partsAreTheNewOnes()
{
    OPEN(page("Calendar", "property list<Item> told\n"
                          "onCalendarPickerChanged: told.push(calendarPicker)"));
    const QPointer<QQuickItem> first = open.part("calendarPicker");
    open.change();
    open.scene.step(24);
    const QQmlListReference told(open.dialog, "told");
    QVERIFY(told.clear());
    QVERIFY(QMetaObject::invokeMethod(open.scene.root(), "change"));
    QVERIFY(first);
    QVERIFY(open.part("calendarPicker"));
    QVERIFY(open.part("calendarPicker") != first);
    QCOMPARE(told.size(), 1);
    QCOMPARE(told.at(0), open.part("calendarPicker"));
}

// There and back before the first way has ended: the field is a new one, as at any other time
void tst_DatePickerDialogSpring::anewWhereItComesBack()
{
    OPEN(page("Input"));
    QVERIFY(QMetaObject::invokeMethod(open.scene.root(), "write", Q_ARG(QVariant, u"x"_s)));
    const QPointer<QQuickItem> first = open.part("inputField");
    QVERIFY(first);
    open.change();
    open.scene.step(24);
    const double height = open.height();
    const double opacity = open.opacity(open.holder("calendarPicker"));
    QVERIFY(QMetaObject::invokeMethod(open.scene.root(), "change"));
    QVERIFY(open.part("inputField"));
    // the old one is gone with the end of the turn, so the two are not one
    QVERIFY(first);
    QVERIFY(open.part("inputField") != first);
    QCOMPARE(open.part("inputField")->property("text").toString(), u"01/15/2016"_s);
    // nothing jumps
    NEAR(open.height(), height, "height");
    QVERIFY(opacity > 0.0 && opacity < 1.0);
    open.scene.step(1500);
    NEAR(open.height(), 270.0, "height");
    QCOMPARE(open.opacity(open.holder("inputField")), 1.0);
    QVERIFY(open.part("inputField")->hasActiveFocus());
}

void tst_DatePickerDialogSpring::focusOfTheField()
{
    OPEN(page("Calendar"));
    open.change();
    const QPointer<QQuickItem> field = open.part("inputField");
    QVERIFY(field);
    QVERIFY(field->hasActiveFocus());
    QCOMPARE(field->property("selectedText").toString(), u"01/15/2016"_s);
    open.scene.step(1500);
    QVERIFY(field->hasActiveFocus());
    open.change();
    QVERIFY(field);
    QVERIFY(!field->hasActiveFocus());
    // the keys stay in the dialog
    open.scene.step(24);
    QTest::keyClick(QGuiApplication::focusWindow(), Qt::Key_Escape);
    open.scene.step(0);
    open.scene.step(400);
    QVERIFY(!open.dialog->property("visible").toBool());
}

void tst_DatePickerDialogSpring::closedOnTheWay_data()
{
    QTest::addColumn<bool>("same");
    QTest::newRow("to the other size") << false;
    QTest::newRow("to the same size") << true;
}

void tst_DatePickerDialogSpring::closedOnTheWay()
{
    QFETCH(bool, same);

    OPEN(page("Calendar", same ? "exit: null" : ""));
    open.change();
    open.scene.step(24);
    // it begins with the field next time: the size it was on its way to
    if (same)
        QVERIFY(QMetaObject::invokeMethod(open.scene.root(), "begin"));
    QVERIFY(QMetaObject::invokeMethod(open.dialog, "close"));
    open.scene.step(0);
    if (!same) {
        open.scene.step(400);
        QVERIFY(!open.dialog->property("visible").toBool());
    }
    QVERIFY(QMetaObject::invokeMethod(open.scene.root(), "openDialog"));
    open.scene.step(0);
    open.scene.frame(); // as in Opened, for the contents that were made anew
    NEAR(open.height(), same ? 270.0 : 568.0, "height");
    if (same) {
        const QQuickItem *entry = open.holder("inputField");
        QVERIFY(entry);
        QCOMPARE(open.opacity(entry), 1.0);
        NEAR(open.place(entry).y(), (98.0 - entry->height()) / 2, "field");
        return;
    }
    QVERIFY(open.part("calendarPicker"));
    QCOMPARE(open.opacity(open.holder("calendarPicker")), 1.0);
    NEAR(open.place(open.holder("calendarPicker")).y(), 0.0, "calendar");
}

// The default level: the contents change at once and the size goes its 200 ms
void tst_DatePickerDialogSpring::material3()
{
    OPEN(page("Calendar").replace("Theme.Material3Expressive", "Theme.Material3"));
    const QPointer<QQuickItem> calendar = open.part("calendarPicker");
    open.change();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!calendar);
    const QQuickItem *entry = open.holder("inputField");
    QVERIFY(entry);
    QCOMPARE(open.opacity(entry), 1.0);
    QVERIFY(!open.box(entry)->clip());
    open.scene.step(100);
    NEAR(open.height(), 473.711, "height");
    // in the middle of the room of the moment
    NEAR(open.place(entry).y(), (open.height() - 172.0 - entry->height()) / 2, "field");
    open.scene.step(100);
    NEAR(open.height(), 270.0, "height");
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_DatePickerDialogSpring>(argc, argv);
}

#include "tst_datepickerdialogspring.moc"
