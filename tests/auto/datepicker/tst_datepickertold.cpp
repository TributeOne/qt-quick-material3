// SPDX-License-Identifier: BSD-3-Clause
#include <QtGui/QAccessible>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQuickControls2/QQuickStyle>
#include <QtGui/QPointingDevice>
#include <QtGui/QWheelEvent>
#include <QtTest/QTest>
#include <QtCore/QElapsedTimer>
#include <QtCore/QPointer>
#include <QtCore/QRegularExpression>
#include <QtCore/QScopeGuard>
#include <QtCore/QTemporaryDir>
#include <QtCore/QThread>

#include <memory>

// What a CalendarDatePicker and a YearPicker tell assistive technology (calendar_date_picker.dart:
// 297-313, 344-356, 397-412, 588-592, 793, 1443-1457, 1701-1705; the group "Semantics" of
// test/calendar_date_picker_test.dart).
class tst_DatePickerTold : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void days();
    void years();
    void pressed();
    void announced();
    void announcedOnAPhone();
    void announcedWhenShown();
    void announcedAfterAReset();
    void goesAtASignal_data();
    void goesAtASignal();
    void announcedBeforeAReset();

private:
    std::unique_ptr<QQuickItem> createFrom(const QByteArray &qml);
    std::unique_ptr<QQuickItem> create(const QByteArray &more = {},
                                       const QByteArray &initialDate = "new Date(2016, 0, 15)");

    QQuickView m_view;
};

static QStringList announcements;

static void listen(QAccessibleEvent *event)
{
    if (event->type() == QAccessible::Announcement)
        announcements << static_cast<QAccessibleAnnouncementEvent *>(event)->message();
}

static void collect(QAccessibleInterface *of, QList<QAccessibleInterface *> &found)
{
    for (int i = 0; i < of->childCount(); ++i) {
        QAccessibleInterface *child = of->child(i);
        // what is hidden is no part of the tree that a platform shows
        if (!child || child->state().invisible)
            continue;
        found.append(child);
        collect(child, found);
    }
}

static QStringList told(QQuickView &view)
{
    QList<QAccessibleInterface *> found;
    collect(QAccessible::queryAccessibleInterface(&view), found);
    QStringList lines;
    for (const QAccessibleInterface *one : std::as_const(found)) {
        QString line = one->role() == QAccessible::Button ? QStringLiteral("button ")
                                                          : QStringLiteral("other ");
        line += one->text(QAccessible::Name).replace(QLatin1Char('\n'), QLatin1Char('|'));
        if (one->state().selected)
            line += QStringLiteral(" (selected)");
        // what macOS, Windows and Android tell of it (accessibility/TellsChecked.qml)
        if (one->state().checkable && one->state().checked)
            line += QStringLiteral(" (checked)");
        if (one->state().disabled)
            line += QStringLiteral(" (disabled)");
        lines.append(line);
    }
    return lines;
}

void tst_DatePickerTold::initTestCase()
{
    QAccessible::setActive(true);
    QAccessible::installUpdateHandler(listen);
    m_view.resize(400, 500);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

void tst_DatePickerTold::init()
{
    QTest::failOnWarning(QRegularExpression(
            QStringLiteral("TypeError|ReferenceError|Binding loop|Unable to|activeFocusOnTab|"
                           "invalid context")));
    announcements.clear();
}

static QByteArray pickerQml(const QByteArray &more, const QByteArray &initialDate)
{
    return "CalendarDatePicker { width: 360; landscape: false\n"
           "Theme.platform: Theme.Linux; locale: Qt.locale(\"en_US\")\n"
           "firstDate: new Date(2016, 0, 2); lastDate: new Date(2018, 11, 31)\n"
           "currentDate: new Date(2016, 0, 3); initialDate: " + initialDate + "\n"
           "function platformOf(name) { Theme.platform = name }\n" + more + " }";
}

std::unique_ptr<QQuickItem> tst_DatePickerTold::create(const QByteArray &more,
                                                       const QByteArray &initialDate)
{
    return createFrom(pickerQml(more, initialDate));
}

std::unique_ptr<QQuickItem> tst_DatePickerTold::createFrom(const QByteArray &qml)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n" + qml, QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    QCoreApplication::processEvents();
    return item;
}

void tst_DatePickerTold::days()
{
    const auto picker = create();
    QVERIFY2(picker, "the page does not load");
    QTRY_VERIFY(told(m_view).size() > 30);
    const QStringList lines = told(m_view);
    // the title, the arrows and the 31 days, and nothing else
    QCOMPARE(lines.size(), 34);
    QCOMPARE(lines.at(0), QStringLiteral("button Select year|January 2016"));
    QCOMPARE(lines.at(1), QStringLiteral("button Previous month (disabled)"));
    QCOMPARE(lines.at(2), QStringLiteral("button Next month"));
    QCOMPARE(lines.at(3), QStringLiteral("button 1, Friday, January 1, 2016 (disabled)"));
    QCOMPARE(lines.at(5), QStringLiteral("button 3, Sunday, January 3, 2016, Today"));
    QCOMPARE(lines.at(17),
             QStringLiteral("button 15, Friday, January 15, 2016 (selected) (checked)"));
}

void tst_DatePickerTold::years()
{
    const auto picker = create("initialCalendarMode: CalendarDatePicker.Year");
    QVERIFY2(picker, "the page does not load");
    QCoreApplication::processEvents();
    const QStringList lines = told(m_view);
    QCOMPARE(lines.at(0), QStringLiteral("button Select year|January 2016"));
    QVERIFY2(lines.contains(QStringLiteral("button 2016 (selected) (checked)")),
             qPrintable(lines.join('\n')));
    QVERIFY(lines.contains(QStringLiteral("button 2017")));
    QVERIFY(lines.contains(QStringLiteral("button 2015 (disabled)")));
    QVERIFY(!lines.contains(QStringLiteral("button Next month")));
    auto *title = QAccessible::queryAccessibleInterface(
            picker->property("modeButton").value<QQuickItem *>());
    QCOMPARE(title->text(QAccessible::Description), QStringLiteral("Expanded"));
}

void tst_DatePickerTold::pressed()
{
    const auto picker = create();
    QVERIFY2(picker, "the page does not load");
    QTRY_VERIFY(told(m_view).size() > 30);
    QList<QAccessibleInterface *> found;
    collect(QAccessible::queryAccessibleInterface(&m_view), found);
    QAccessibleInterface *day = found.at(12);
    QVERIFY(day->actionInterface());
    day->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QVERIFY(day->state().selected);
    QVERIFY(day->state().checkable);
    QVERIFY(day->state().checked);
    QVERIFY(!found.at(17)->state().checked);
    QCOMPARE(picker->property("selectedDate").toDateTime().toLocalTime().date(),
             QDate(2016, 1, 10));
}

void tst_DatePickerTold::announced()
{
    const auto picker = create("Component.onCompleted: platformOf(Theme.Linux)");
    QVERIFY2(picker, "the page does not load");
    QTRY_COMPARE(announcements, QStringList { QStringLiteral("Friday, January 15, 2016") });
    announcements.clear();
    QTRY_VERIFY(told(m_view).size() > 30);
    QList<QAccessibleInterface *> found;
    collect(QAccessible::queryAccessibleInterface(&m_view), found);
    found.at(5)->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QTRY_COMPARE(announcements,
                 QStringList { QStringLiteral("Selected Sunday, January 3, 2016, Today") });
    announcements.clear();
    found.at(2)->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QTRY_COMPARE(announcements, QStringList { QStringLiteral("February 2016") });
    announcements.clear();
    // the year and the month of the chosen day, not those that are shown (:344-356)
    auto *title = QAccessible::queryAccessibleInterface(
            picker->property("modeButton").value<QQuickItem *>());
    title->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QTRY_COMPARE(announcements, QStringList { QStringLiteral("2016") });
    announcements.clear();
    title->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QTRY_COMPARE(announcements, QStringList { QStringLiteral("January 2016") });
}

void tst_DatePickerTold::announcedOnAPhone()
{
    const auto picker = create("Component.onCompleted: platformOf(Theme.Android)");
    QVERIFY2(picker, "the page does not load");
    QTRY_COMPARE(announcements.size(), 1);
    QTRY_VERIFY(told(m_view).size() > 30);
    QList<QAccessibleInterface *> found;
    collect(QAccessible::queryAccessibleInterface(&m_view), found);
    found.at(5)->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QTest::qWait(50);
    QCOMPARE(announcements.size(), 1);
}

// Once, when it is first seen
void tst_DatePickerTold::announcedWhenShown()
{
    const auto picker = create("visible: false");
    QVERIFY2(picker, "the page does not load");
    QTest::qWait(50);
    QCOMPARE(announcements.size(), 0);
    picker->setVisible(true);
    QTRY_COMPARE(announcements.size(), 1);
    picker->setVisible(false);
    picker->setVisible(true);
    QTest::qWait(50);
    QCOMPARE(announcements.size(), 1);
    const auto other = create({}, "undefined");
    QVERIFY2(other, "the page does not load");
    QTest::qWait(50);
    QCOMPARE(announcements.size(), 1);
}

// As with another key in the source (:286-313)
void tst_DatePickerTold::announcedAfterAReset()
{
    const auto picker = create();
    QVERIFY2(picker, "the page does not load");
    QTRY_COMPARE(announcements.size(), 1);
    announcements.clear();
    QVERIFY(QMetaObject::invokeMethod(picker.get(), "reset"));
    QTRY_COMPARE(announcements, QStringList { QStringLiteral("Friday, January 15, 2016") });
}

// ------------------------------------------------------------------ a picker that goes meanwhile

// A page that does away with its picker when it hears of a signal. A Loader ends the context of
// what it unloads at once and deletes it later, where destroy() does both later.
static QByteArray pageQml(const QByteArray &platform, const QByteArray &type,
                          const QByteArray &more, const QByteArray &signal, const QByteArray &way)
{
    const QByteArray picker = type + " { width: 360; Theme.platform: Theme." + platform + "\n"
            "locale: Qt.locale(\"en_US\")\n"
            "firstDate: new Date(2016, 0, 2); lastDate: new Date(2018, 11, 31)\n" + more + "\n"
            "on" + signal + ": page.leave() }";
    return "Item { id: page; width: 360; height: 400\n"
           "property Item picker: null\n"
           // from when on it leaves, and how often it was asked to
           "property bool leaves: false; property int asked: 0\n"
           "property url other\n"
           "Component { id: made; " + picker + " }\n"
           "Component { id: another; Item {} }\n"
           "Loader { id: loader }\n"
           "Component.onCompleted: {\n"
           "    if (\"" + way + "\" === \"destroy\") {\n"
           "        picker = made.createObject(page);\n"
           "    } else {\n"
           "        loader.sourceComponent = made;\n"
           "        picker = loader.item;\n"
           "    }\n"
           "}\n"
           "function leave() {\n"
           "    if (!leaves || asked++ > 0)\n"
           "        return;\n"
           "    switch (\"" + way + "\") {\n"
           "    case \"destroy\": picker.destroy(); break;\n"
           "    case \"component\": loader.sourceComponent = another; break;\n"
           "    case \"source\": loader.source = other; break;\n"
           "    }\n"
           "} }";
}

// The item in another one that has this value
static QQuickItem *below(const QQuickItem *of, const char *name, int value)
{
    const QList<QQuickItem *> children = of ? of->childItems() : QList<QQuickItem *>();
    for (QQuickItem *child : children) {
        if (child->isVisible() && child->property(name).toInt() == value)
            return child;
        if (QQuickItem *found = below(child, name, value))
            return found;
    }
    return nullptr;
}

void tst_DatePickerTold::goesAtASignal_data()
{
    QTest::addColumn<QByteArray>("type");
    QTest::addColumn<QByteArray>("signal");
    QTest::addColumn<QByteArray>("by");
    QTest::addColumn<QByteArray>("way");
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<QStringList>("announced");

    const QStringList chosen { QStringLiteral("Selected Sunday, January 3, 2016, Today") };
    const QStringList february { QStringLiteral("February 2016") };
    const QStringList initial { QStringLiteral("Friday, January 15, 2016") };
    enum When {
        Always,
        // The source announces it on a desktop alone
        OnADesktop,
        // No announcement of a change, but of a picker that is seen anew. The one of a Loader is
        // none any more by then.
        WhereItIsThere,
    };
    const struct
    {
        const char *type;
        const char *signal;
        const char *by;
        QStringList announced;
        When when = Always;
    } rows[] = {
        { "CalendarDatePicker", "DateChanged", "a day", chosen, OnADesktop },
        { "CalendarDatePicker", "SelectedDateChanged", "a day", chosen, OnADesktop },
        { "CalendarDatePicker", "DisplayedMonthChanged", "an arrow", february },
        { "CalendarDatePicker", "DisplayedMonthChanged", "a key", february },
        { "CalendarDatePicker", "DisplayedMonthChanged", "a swipe", february },
        { "CalendarDatePicker", "DisplayedMonthChanged", "a touchpad", february },
        { "CalendarDatePicker", "ShowsYearsChanged", "the title", { QStringLiteral("2016") } },
        { "CalendarDatePicker", "ShowsYearsChanged", "the title, back",
          { QStringLiteral("January 2016") } },
        { "CalendarDatePicker", "ShowsYearsChanged", "a year", {} },
        { "CalendarDatePicker", "DisplayedMonthChanged", "a year", {} },
        { "CalendarDatePicker", "SelectedDateChanged", "a year", {} },
        { "CalendarDatePicker", "DateChanged", "a year", {} },
        { "CalendarDatePicker", "SelectedDateChanged", "reset()", initial, WhereItIsThere },
        { "CalendarDatePicker", "DisplayedMonthChanged", "reset()", initial, WhereItIsThere },
        { "CalendarDatePicker", "ShowsYearsChanged", "reset()", initial, WhereItIsThere },
        { "CalendarDatePicker", "CurrentDateChanged", "another day", initial, WhereItIsThere },
        { "CalendarDatePicker", "FirstDateChanged", "another range", {} },
        { "CalendarDatePicker", "DisplayedMonthChanged", "another range", {} },
        { "YearPicker", "DateChanged", "a year", {} },
        { "YearPicker", "SelectedDateChanged", "another date", {} },
        { "YearPicker", "CurrentDateChanged", "another day", {} },
        { "YearPicker", "FirstDateChanged", "another range", {} },
    };
    for (const auto &row : rows) {
        for (const QByteArray way : { "destroy", "component", "source" }) {
            for (const QByteArray platform : { "MacOS", "Android" }) {
                const bool silent = (row.when == OnADesktop && platform != "MacOS")
                        || (row.when == WhereItIsThere && way != "destroy");
                QTest::addRow("%s, %s, %s, %s, %s", row.type, row.signal, row.by, way.constData(),
                              platform.constData())
                        << QByteArray(row.type) << QByteArray(row.signal) << QByteArray(row.by)
                        << way << platform << (silent ? QStringList() : row.announced);
            }
        }
    }
}

// An app may close a dialog or leave a page when it hears of a choice. What the picker still does
// after its signal asks for nothing of a picker that is gone, and what the source announces in the
// call in which it tells the app is announced (:344-356, 392-414, 777-796).
void tst_DatePickerTold::goesAtASignal()
{
    QFETCH(QByteArray, type);
    QFETCH(QByteArray, signal);
    QFETCH(QByteArray, by);
    QFETCH(QByteArray, way);
    QFETCH(QByteArray, platform);
    QFETCH(QStringList, announced);
    QTest::failOnWarning(QRegularExpression(QStringLiteral(".")));

    const QByteArray zone = qgetenv("TZ");
    const auto restore = qScopeGuard([&] {
        zone.isEmpty() ? qunsetenv("TZ") : qputenv("TZ", zone);
    });
    const bool byClock = by == "another day";
    QByteArray more = by == "a key" ? "initialDate: new Date(2016, 0, 29)\n"
            : type == "YearPicker"  ? "selectedDate: new Date(2016, 0, 15); height: 336\n"
                                    : "initialDate: new Date(2016, 0, 15)\n";
    if (type == "CalendarDatePicker")
        more += "landscape: false\n";
    if (byClock) {
        // the two are 25 hours apart, so it is never the same day in both
        qputenv("TZ", "Pacific/Pago_Pago");
        more += "visible: false\n";
    } else {
        more += "currentDate: new Date(2016, 0, 3)\n";
    }
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QFile other(directory.filePath(QStringLiteral("Other.qml")));
    QVERIFY(other.open(QIODevice::WriteOnly) && other.write("import QtQuick\nItem {}\n") > 0);
    other.close();
    const auto page = createFrom(pageQml(platform, type, more, signal, way));
    QVERIFY2(page, "the page does not load");
    page->setProperty("other", QUrl::fromLocalFile(other.fileName()));
    const QPointer<QQuickItem> picker = page->property("picker").value<QQuickItem *>();
    QVERIFY2(picker, "the page does not load");

    const auto part = [&](const char *name) {
        return picker->property(name).value<QQuickItem *>();
    };
    const auto press = [&](QQuickItem *button) {
        QVERIFY(button);
        QAccessible::queryAccessibleInterface(button)->actionInterface()->doAction(
                QAccessibleActionInterface::pressAction());
    };
    const auto day = [&](int number) {
        return below(picker, "day", int(QDate(2016, 1, number).toJulianDay()));
    };
    const auto year = [&](int number) { return below(picker, "year", number); };
    if (type == "CalendarDatePicker" && !byClock) {
        QTRY_COMPARE(announcements.size(), 1);
        QTRY_VERIFY(day(15));
    }
    if (by == "a year" && type == "CalendarDatePicker") {
        press(part("modeButton"));
        QTRY_VERIFY(year(2017));
    } else if (by == "the title, back") {
        press(part("modeButton"));
    } else if (by == "reset()") {
        press(day(10));
        press(part("nextButton"));
        QTRY_VERIFY(!part("pagesItem")->property("moving").toBool());
        press(part("modeButton"));
    } else if (type == "YearPicker" && !byClock) {
        QTRY_VERIFY(year(2017));
    }
    if (QTest::currentTestFailed())
        return;
    announcements.clear();
    page->setProperty("leaves", true);
    // The clocks and the events go on, without what Qt deletes later: qWait() would delete it
    const auto run = [](int milliseconds) {
        QElapsedTimer timer;
        timer.start();
        do {
            QCoreApplication::processEvents();
            QThread::msleep(2);
        } while (timer.elapsed() < milliseconds);
    };

    const auto touch = [&](int step) {
        const QPoint at(300 - 20 * step, 200);
        static QPointingDevice *device = QTest::createTouchDevice();
        auto sequence = QTest::touchEvent(&m_view, device);
        if (step == 0)
            sequence.press(0, at, &m_view);
        else if (step == 14)
            sequence.release(0, at, &m_view);
        else
            sequence.move(0, at, &m_view);
    };
    if (by == "a day") {
        press(day(3));
    } else if (by == "an arrow") {
        press(part("nextButton"));
    } else if (by == "a key") {
        day(29)->forceActiveFocus(Qt::TabFocusReason);
        QTest::keyClick(&m_view, Qt::Key_Down);
    } else if (by == "a swipe") {
        for (int step = 0; step <= 14; ++step) {
            touch(step);
            run(5);
        }
    } else if (by == "a touchpad") {
        static const QPointingDevice pad(QStringLiteral("test touchpad"), 4713,
                                         QInputDevice::DeviceType::TouchPad,
                                         QPointingDevice::PointerType::Finger,
                                         QInputDevice::Capability::Position
                                                 | QInputDevice::Capability::PixelScroll,
                                         2, 1);
        const QPointF at(180, 200);
        for (int step = 0; step <= 14; ++step) {
            const QPoint delta(step == 0 || step == 14 ? 0 : -20, 0);
            QWheelEvent event(at, m_view.mapToGlobal(at), delta, delta * 2, Qt::NoButton,
                              Qt::NoModifier,
                              step == 0           ? Qt::ScrollBegin
                                      : step < 14 ? Qt::ScrollUpdate
                                                  : Qt::ScrollEnd,
                              false, Qt::MouseEventSynthesizedBySystem, &pad);
            event.setTimestamp(quint64(1000 + 10 * step));
            QCoreApplication::sendEvent(&m_view, &event);
            run(5);
        }
    } else if (by == "the title" || by == "the title, back") {
        press(part("modeButton"));
    } else if (by == "a year") {
        press(year(2017));
    } else if (by == "reset()") {
        QMetaObject::invokeMethod(picker, "reset");
    } else if (byClock) {
        qputenv("TZ", "Pacific/Kiritimati");
        picker->setVisible(true);
    } else if (by == "another range") {
        picker->setProperty("firstDate", QDateTime(QDate(2016, 3, 1), QTime()));
    } else if (by == "another date") {
        picker->setProperty("selectedDate", QDateTime(QDate(2017, 3, 1), QTime()));
    }
    if (QTest::currentTestFailed())
        return;
    for (int i = 0; i < 100 && page->property("asked").toInt() == 0; ++i)
        run(20);
    QVERIFY(page->property("asked").toInt() > 0);
    // First the clocks alone, for longer than its pages move, and then what Qt deletes later: no
    // way that it had begun may ask for what is gone. A picker that goes in an event, as with a
    // month that comes with a frame, is deleted by the next one already (QObject::deleteLater()).
    run(250);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QTRY_VERIFY(!picker);
    QTest::qWait(50);
    QCOMPARE(announcements, announced);
}

// The day that was chosen, and then the one that is there after the reset
void tst_DatePickerTold::announcedBeforeAReset()
{
    const auto picker = create("onDateChanged: reset()");
    QVERIFY2(picker, "the page does not load");
    QTRY_COMPARE(announcements.size(), 1);
    announcements.clear();
    QTRY_VERIFY(told(m_view).size() > 30);
    QList<QAccessibleInterface *> found;
    collect(QAccessible::queryAccessibleInterface(&m_view), found);
    found.at(5)->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QTRY_COMPARE(announcements.size(), 2);
    QCOMPARE(announcements,
             (QStringList { QStringLiteral("Selected Sunday, January 3, 2016, Today"),
                            QStringLiteral("Friday, January 15, 2016") }));
}

int main(int argc, char *argv[])
{
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    QGuiApplication app(argc, argv);
    tst_DatePickerTold test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_datepickertold.moc"
