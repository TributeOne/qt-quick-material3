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

private:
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
            QStringLiteral("TypeError|ReferenceError|Binding loop|Unable to|activeFocusOnTab")));
    announcements.clear();
}

std::unique_ptr<QQuickItem> tst_DatePickerTold::create(const QByteArray &more,
                                                       const QByteArray &initialDate)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n"
                      "CalendarDatePicker { width: 360; landscape: false\n"
                      "Theme.platform: Theme.Linux; locale: Qt.locale(\"en_US\")\n"
                      "firstDate: new Date(2016, 0, 2); lastDate: new Date(2018, 11, 31)\n"
                      "currentDate: new Date(2016, 0, 3); initialDate: " + initialDate + "\n"
                      "function platformOf(name) { Theme.platform = name }\n"
                              + more + " }",
                      QUrl());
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
    QVERIFY(picker);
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
    QVERIFY(picker);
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
    QVERIFY(picker);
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
    QVERIFY(picker);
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
    QVERIFY(picker);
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
    QVERIFY(picker);
    QTest::qWait(50);
    QCOMPARE(announcements.size(), 0);
    picker->setVisible(true);
    QTRY_COMPARE(announcements.size(), 1);
    picker->setVisible(false);
    picker->setVisible(true);
    QTest::qWait(50);
    QCOMPARE(announcements.size(), 1);
    const auto other = create({}, "undefined");
    QVERIFY(other);
    QTest::qWait(50);
    QCOMPARE(announcements.size(), 1);
}

// As with another key in the source (:286-313)
void tst_DatePickerTold::announcedAfterAReset()
{
    const auto picker = create();
    QVERIFY(picker);
    QTRY_COMPARE(announcements.size(), 1);
    announcements.clear();
    QVERIFY(QMetaObject::invokeMethod(picker.get(), "reset"));
    QTRY_COMPARE(announcements, QStringList { QStringLiteral("Friday, January 15, 2016") });
}

int main(int argc, char *argv[])
{
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    QGuiApplication app(argc, argv);
    tst_DatePickerTold test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_datepickertold.moc"
