// SPDX-License-Identifier: BSD-3-Clause
#include <QtGui/QAccessible>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQuickControls2/QQuickStyle>
#include <QtTest/QTest>
#include <QtCore/QRegularExpression>

#include <memory>

// What a TimePicker tells assistive technology, and what that does with it (time_picker.dart:
// 334-341, 399-462, 532-573, 797-805, 3077; test/time_picker_test.dart:1399-1670)
class tst_TimePickerTold : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void all();
    void all24();
    void upAndDown_data();
    void upAndDown();
    void valueIsSet_data();
    void valueIsSet();
    void pressed();
    void changed();
    void tapsOnWhatIsChosen();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &more = {},
                                       const QByteArray &time = "hour: 7, minute: 15");

    QQuickView m_view;
};

static QStringList announcements;
static QList<QAccessible::Event> events;

static void listen(QAccessibleEvent *event)
{
    events << event->type();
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
    for (QAccessibleInterface *one : std::as_const(found)) {
        QString line;
        switch (one->role()) {
        case QAccessible::Button:
            line = QStringLiteral("button ");
            break;
        case QAccessible::SpinBox:
            line = QStringLiteral("spin box ");
            break;
        case QAccessible::Grouping:
            line = QStringLiteral("group ");
            break;
        case QAccessible::StaticText:
            line = QStringLiteral("text ");
            break;
        default:
            line = QStringLiteral("other ");
        }
        line += one->text(QAccessible::Name).replace(QChar(0x202f), QLatin1Char(' '));
        if (one->valueInterface())
            line += u' ' + one->valueInterface()->currentValue().toString();
        if (one->state().selected)
            line += QStringLiteral(" (selected)");
        // what macOS, Windows and Android tell of it (accessibility/TellsChecked.qml)
        if (one->state().checkable && one->state().checked)
            line += QStringLiteral(" (checked)");
        lines.append(line);
    }
    return lines;
}

void tst_TimePickerTold::initTestCase()
{
    QAccessible::setActive(true);
    QAccessible::installUpdateHandler(listen);
    m_view.resize(400, 500);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

void tst_TimePickerTold::init()
{
    QTest::failOnWarning(QRegularExpression(
            QStringLiteral("TypeError|ReferenceError|Binding loop|Unable to|activeFocusOnTab")));
}

std::unique_ptr<QQuickItem> tst_TimePickerTold::create(const QByteArray &more,
                                                       const QByteArray &time)
{
    QQmlComponent component(m_view.engine());
    component.setData(QByteArray("import QtQuick\nimport Material3\n")
                              + "TimePicker { width: 310; height: 420; landscape: false\n"
                      "locale: Qt.locale(\"en_US\"); initialTime: ({ " + time + " })\n"
                      "property int given: 0; onTimeChanged: given++\n"
                              + more + " }",
                      QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    QCoreApplication::processEvents();
    announcements.clear();
    events.clear();
    return item;
}

static QAccessibleInterface *interfaceOf(const QQuickItem *picker, const char *name)
{
    return QAccessible::queryAccessibleInterface(picker->property(name).value<QQuickItem *>());
}

// In the order of reading, and nothing of the dial
void tst_TimePickerTold::all()
{
    const auto picker = create();
    QVERIFY(picker);
    QTRY_COMPARE(told(m_view),
                 QStringList({ QStringLiteral("group 7:15 AM"), QStringLiteral("text Select time"),
                               QStringLiteral("spin box Select hours 7"),
                               QStringLiteral("spin box Select minutes 15"),
                               QStringLiteral("button AM (selected) (checked)"),
                               QStringLiteral("button PM") }));
    QVERIFY(interfaceOf(picker.get(), "pmItem")->state().checkable);
}

void tst_TimePickerTold::all24()
{
    const auto picker = create("alwaysUse24HourFormat: true");
    QVERIFY(picker);
    QTRY_COMPARE(told(m_view),
                 QStringList({ QStringLiteral("group 07:15"), QStringLiteral("text Select time"),
                               QStringLiteral("spin box Select hours 7"),
                               QStringLiteral("spin box Select minutes 15") }));
}

void tst_TimePickerTold::upAndDown_data()
{
    QTest::addColumn<QByteArray>("more");
    QTest::addColumn<QByteArray>("time");
    QTest::addColumn<QByteArray>("item");
    QTest::addColumn<QVariant>("from");
    QTest::addColumn<QVariant>("to");
    QTest::addColumn<QVariant>("up");
    QTest::addColumn<QVariant>("down");
    const auto time = [](int hour, int minute) {
        return "hour: " + QByteArray::number(hour) + ", minute: " + QByteArray::number(minute);
    };
    const QByteArray half;
    const QByteArray day = "alwaysUse24HourFormat: true";
    // test/time_picker_test.dart:1616-1670; round and round, and within a half of the day
    QTest::newRow("hour") << half << time(7, 15) << QByteArray("hourItem") << QVariant(1) << QVariant(12)
                          << QVariant(8) << QVariant(6);
    QTest::newRow("11 AM") << half << time(11, 0) << QByteArray("hourItem") << QVariant(1) << QVariant(12)
                           << QVariant(12) << QVariant(10);
    QTest::newRow("12 PM") << half << time(12, 0) << QByteArray("hourItem") << QVariant(1) << QVariant(12)
                           << QVariant(1) << QVariant(11);
    QTest::newRow("23") << day << time(23, 0) << QByteArray("hourItem") << QVariant(0)
                        << QVariant(23) << QVariant(0) << QVariant(22);
    QTest::newRow("0") << day << time(0, 0) << QByteArray("hourItem") << QVariant(0) << QVariant(23)
                       << QVariant(1) << QVariant(23);
    QTest::newRow("minute") << half << time(7, 15) << QByteArray("minuteItem") << QVariant(0)
                            << QVariant(59) << QVariant(16) << QVariant(14);
    QTest::newRow("59 minutes") << half << time(7, 59) << QByteArray("minuteItem") << QVariant(0)
                                << QVariant(59) << QVariant(0) << QVariant(58);
    QTest::newRow("0 minutes") << half << time(7, 0) << QByteArray("minuteItem") << QVariant(0)
                               << QVariant(59) << QVariant(1) << QVariant(59);
}

void tst_TimePickerTold::upAndDown()
{
    QFETCH(QByteArray, more);
    QFETCH(QByteArray, time);
    QFETCH(QByteArray, item);
    const auto picker = create(more, time);
    QVERIFY(picker);
    QAccessibleInterface *box = interfaceOf(picker.get(), item.constData());
    QVERIFY(box && box->valueInterface() && box->actionInterface());
    const QAccessibleValueInterface *value = box->valueInterface();
    QTEST(value->minimumValue(), "from");
    QTEST(value->maximumValue(), "to");
    const QVariant before = value->currentValue();
    const auto isPm = [&] {
        return more.isEmpty()
                && picker->property("pmItem").value<QQuickItem *>()->property("selected").toBool();
    };
    const bool pm = isPm();
    box->actionInterface()->doAction(QAccessibleActionInterface::increaseAction());
    QTEST(value->currentValue(), "up");
    QCOMPARE(isPm(), pm);
    box->actionInterface()->doAction(QAccessibleActionInterface::decreaseAction());
    QCOMPARE(value->currentValue(), before);
    box->actionInterface()->doAction(QAccessibleActionInterface::decreaseAction());
    QTEST(value->currentValue(), "down");
    QCOMPARE(isPm(), pm);
    QCOMPARE(picker->property("given").toInt(), 3);
}

void tst_TimePickerTold::valueIsSet_data()
{
    QTest::addColumn<QByteArray>("more");
    QTest::addColumn<QByteArray>("time");
    QTest::addColumn<QByteArray>("item");
    QTest::addColumn<int>("value");
    QTest::addColumn<int>("shown");
    QTest::addColumn<QByteArray>("chosen");
    const QByteArray day = "alwaysUse24HourFormat: true";
    const auto row = [](const char *name, const QByteArray &more, const QByteArray &time,
                        const char *item, int value, int shown, const char *chosen) {
        QTest::newRow(name) << more << time << QByteArray(item) << value << shown
                            << QByteArray(chosen);
    };
    row("hour", {}, "hour: 7, minute: 15", "hourItem", 9, 9, "9:15");
    // in its half of the day
    row("hour, PM", {}, "hour: 19, minute: 15", "hourItem", 9, 9, "21:15");
    row("12", {}, "hour: 19, minute: 15", "hourItem", 12, 12, "12:15");
    row("hour of 24", day, "hour: 7, minute: 15", "hourItem", 21, 21, "21:15");
    row("minute", {}, "hour: 7, minute: 15", "minuteItem", 0, 0, "7:0");
    row("the same", {}, "hour: 7, minute: 15", "hourItem", 7, 7, "");
    // none of a clock
    row("13 of 12", {}, "hour: 7, minute: 15", "hourItem", 13, 7, "");
    row("0 of 12", {}, "hour: 7, minute: 15", "hourItem", 0, 7, "");
    row("60 minutes", {}, "hour: 7, minute: 15", "minuteItem", 60, 15, "");
}

// Beside the steps, which are all the source has, Qt lets a value be set
void tst_TimePickerTold::valueIsSet()
{
    QFETCH(QByteArray, more);
    QFETCH(QByteArray, time);
    QFETCH(QByteArray, item);
    QFETCH(int, value);
    QFETCH(int, shown);
    QFETCH(QByteArray, chosen);
    const auto picker = create(more + "\nproperty string told: \"\"\n"
                                      "Component.onCompleted: timeChanged.connect("
                                      "time => told += time.hour + \":\" + time.minute)",
                               time);
    QVERIFY(picker);
    QAccessibleInterface *of = interfaceOf(picker.get(), item.constData());
    QVERIFY(of && of->valueInterface());
    QAccessibleValueInterface *box = of->valueInterface();
    QVERIFY(box);
    box->setCurrentValue(value);
    QCOMPARE(box->currentValue().toInt(), shown);
    QCOMPARE(picker->property("told").toString(), QString::fromLatin1(chosen));
    // and the value still follows the time
    QVERIFY(QMetaObject::invokeMethod(picker.get(), "reset"));
    QCOMPARE(box->currentValue().toInt(), item == "minuteItem" ? 15 : 7);
}

void tst_TimePickerTold::pressed()
{
    const auto picker = create();
    QVERIFY(picker);
    const auto press = [&](const char *name) {
        QAccessibleActionInterface *actions = interfaceOf(picker.get(), name)->actionInterface();
        QVERIFY(actions->actionNames().contains(QAccessibleActionInterface::pressAction()));
        actions->doAction(QAccessibleActionInterface::pressAction());
    };
    press("minuteItem");
    QVERIFY(picker->property("minuteItem").value<QQuickItem *>()->property("selected").toBool());
    press("hourItem");
    QVERIFY(picker->property("hourItem").value<QQuickItem *>()->property("selected").toBool());
    press("pmItem");
    const QAccessible::State pm = interfaceOf(picker.get(), "pmItem")->state();
    QVERIFY(pm.selected);
    QVERIFY(pm.checkable);
    QVERIFY(pm.checked);
    const QAccessible::State am = interfaceOf(picker.get(), "amItem")->state();
    QVERIFY(!am.selected);
    QVERIFY(!am.checked);
    QCOMPARE(picker->property("given").toInt(), 1);
}

// A new value is told as one, and nothing is announced beside it, as in the original
void tst_TimePickerTold::changed()
{
    const auto picker = create();
    QVERIFY(picker);
    QAccessibleInterface *box = interfaceOf(picker.get(), "hourItem");
    QVERIFY(box && box->valueInterface() && box->actionInterface());
    box->actionInterface()->doAction(QAccessibleActionInterface::increaseAction());
    QCOMPARE(events.count(QAccessible::ValueChanged), 1);
    // also where it was set from outside, or refused
    events.clear();
    QAccessibleValueInterface *hour = box->valueInterface();
    hour->setCurrentValue(10);
    QCOMPARE(events.count(QAccessible::ValueChanged), 1);
    hour->setCurrentValue(13);
    QCOMPARE(events.count(QAccessible::ValueChanged), 2);
    QCOMPARE(announcements, QStringList());
}

// One tap and two on the hour, which is being chosen already, leave nothing behind
// As in the source's mode dialOnly (time_picker.dart:386, 3013-3021, 2997-3001), measured there
void tst_TimePickerTold::tapsOnWhatIsChosen()
{
    const auto picker = create();
    QVERIFY(picker);
    const QStringList before = told(m_view);
    for (const char *name : { "hourItem", "amItem" }) {
        auto *button = picker->property(name).value<QQuickItem *>();
        const QPoint place =
                button->mapToScene(QPointF(button->width() / 2, button->height() / 2)).toPoint();
        QTest::mouseClick(&m_view, Qt::LeftButton, {}, place);
        QCOMPARE(told(m_view), before);
        QTest::mouseDClick(&m_view, Qt::LeftButton, {}, place);
        QCOMPARE(told(m_view), before);
        QVERIFY(!button->hasActiveFocus());
    }
    QVERIFY(picker->property("hourItem").value<QQuickItem *>()->property("selected").toBool());
    QTest::qWait(50);
    QCOMPARE(announcements, QStringList());
    QCOMPARE(picker->property("given").toInt(), 0);
}

int main(int argc, char *argv[])
{
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    QGuiApplication app(argc, argv);
    tst_TimePickerTold test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_timepickertold.moc"
