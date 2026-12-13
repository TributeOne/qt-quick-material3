// SPDX-License-Identifier: BSD-3-Clause
#include <QtGui/QAccessible>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <memory>

// A scroll bar as assistive technology sees it: the role, the steps and the value of Qt's
// templates, which can be read and set whether the bar is seen or not, and an app's own name
// and role. Qt Quick Controls tells it only while accessibility is in use, so this is a
// program of its own that switches it on before anything is loaded.
class tst_ScrollbarAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void scrollBar();
    void unseen_data();
    void unseen();
    void ignoredOnPhones_data();
    void ignoredOnPhones();
    void alwaysOff();
    void scrollIndicator();
    void ofTheApp();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &bar);
    void drawn();

    QQuickView m_view;
};

void tst_ScrollbarAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(100, 400);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_ScrollbarAccessible::create(const QByteArray &bar)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport QtQuick.Controls\nimport Material3\n"
                      "Flickable { width: 100; height: 400; contentHeight: 1000\n"
                      "Theme.brightness: Theme.Light\n" + bar + " }",
                      QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    return item;
}

// A picture of what is there now
void tst_ScrollbarAccessible::drawn()
{
    QSignalSpy frames(&m_view, &QQuickWindow::frameSwapped);
    m_view.update();
    QTRY_VERIFY(frames.count() > 0);
}

static QAccessibleInterface *bar(const QQuickItem *list)
{
    auto *item = list->findChild<QQuickItem *>("bar");
    return item ? QAccessible::queryAccessibleInterface(item) : nullptr;
}

void tst_ScrollbarAccessible::scrollBar()
{
    const auto list = create("ScrollBar.vertical: ScrollBar { objectName: \"bar\" }");
    QVERIFY(list);
    auto *accessible = bar(list.get());
    QVERIFY(accessible);
    QCOMPARE(accessible->role(), QAccessible::ScrollBar);
    QVERIFY(accessible->valueInterface());
    // what is there with the first picture is no movement
    drawn();
    list->setProperty("contentY", 250);
    QCOMPARE(accessible->valueInterface()->currentValue().toDouble(), 250.0 / 6);
    auto *actions = accessible->actionInterface();
    QVERIFY(actions);
    actions->doAction(QAccessibleActionInterface::increaseAction());
    QCOMPARE(list->property("contentY").toDouble(), 350.0);
    actions->doAction(QAccessibleActionInterface::decreaseAction());
    QCOMPARE(list->property("contentY").toDouble(), 250.0);
    // nothing of what the style puts into it is told apart
    QTRY_VERIFY(list->findChild<QQuickItem *>("bar")->property("thumbItem").value<QQuickItem *>());
    QCOMPARE(accessible->childCount(), 0);
}

void tst_ScrollbarAccessible::unseen_data()
{
    QTest::addColumn<QByteArray>("more");
    QTest::addColumn<bool>("seenBefore");
    for (const QByteArray platform : { "MacOS", "IOS", "Android" }) {
        for (const QByteArray interactive : { "true", "false" }) {
            for (const bool seenBefore : { false, true }) {
                QTest::addRow("%s, list interactive %s, %s", platform.constData(),
                              interactive.constData(), seenBefore ? "faded" : "never seen")
                        << "Theme.platform: Theme." + platform + "; interactive: " + interactive
                                + "\n"
                        << seenBefore;
            }
        }
    }
}

// In the tree of its list, with its role and a value that scrolls the list
void tst_ScrollbarAccessible::unseen()
{
    QFETCH(const QByteArray, more);
    QFETCH(const bool, seenBefore);
    const auto list = create(more + "ScrollBar.vertical: ScrollBar { objectName: \"bar\"\n"
                                    "Accessible.ignored: false }");
    QVERIFY(list);
    const auto *item = list->findChild<QQuickItem *>("bar");
    const auto *look = item->property("background").value<QQuickItem *>();
    // where the list is at first is no movement
    drawn();
    if (seenBefore) {
        list->setProperty("contentY", 60);
        QTRY_COMPARE(look->opacity(), 1.0);
        QTRY_COMPARE(look->opacity(), 0.0);
    } else {
        QVERIFY(!item->property("thumbItem").value<QQuickItem *>());
    }
    QCOMPARE(look->opacity(), 0.0);

    auto *accessible = bar(list.get());
    QVERIFY(accessible);
    const auto *parent = accessible->parent();
    QVERIFY(parent);
    QVERIFY(parent->indexOfChild(accessible) >= 0);
    QCOMPARE(accessible->role(), QAccessible::ScrollBar);
    QVERIFY(!accessible->state().invisible);
    QVERIFY(!accessible->state().offscreen);
    QVERIFY(!accessible->state().disabled);
    QCOMPARE(accessible->rect().height(), 400);
    auto *value = accessible->valueInterface();
    QVERIFY(value);
    QCOMPARE(value->minimumValue().toDouble(), 0.0);
    QCOMPARE(value->maximumValue().toDouble(), 100.0);
    QCOMPARE(value->currentValue().toDouble(), seenBefore ? 10.0 : 0.0);
    // it takes no press all the same
    QCOMPARE(item->acceptedMouseButtons(), Qt::MouseButtons(Qt::NoButton));
    QVERIFY(!item->acceptTouchEvents());

    value->setCurrentValue(50.0);
    QCOMPARE(list->property("contentY").toDouble(), 300.0);
    QCOMPARE(value->currentValue().toDouble(), 50.0);
    // and it goes on telling where the list is
    list->setProperty("contentY", 150);
    QCOMPARE(value->currentValue().toDouble(), 25.0);
    list->setProperty("contentHeight", 700);
    QCOMPARE(value->currentValue().toDouble(), 50.0);
    QCOMPARE(list->property("contentY").toDouble(), 150.0);
}

void tst_ScrollbarAccessible::ignoredOnPhones_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<QByteArray>("more");
    QTest::addColumn<bool>("told");
    QTest::newRow("MacOS") << QByteArray("MacOS") << QByteArray() << true;
    QTest::newRow("Windows") << QByteArray("Windows") << QByteArray() << true;
    QTest::newRow("iOS") << QByteArray("IOS") << QByteArray() << false;
    QTest::newRow("Android") << QByteArray("Android") << QByteArray() << false;
    QTest::newRow("iOS, the app wants it") << QByteArray("IOS")
                                           << QByteArray("Accessible.ignored: false") << true;
    QTest::newRow("MacOS, the app does not") << QByteArray("MacOS")
                                             << QByteArray("Accessible.ignored: true") << false;
}

// Whether the bar is among what its list tells
void tst_ScrollbarAccessible::ignoredOnPhones()
{
    QFETCH(const QByteArray, platform);
    QFETCH(const QByteArray, more);
    QFETCH(const bool, told);
    const auto list = create("Accessible.role: Accessible.List; Theme.platform: Theme." + platform
                             + "\nScrollBar.vertical: ScrollBar { " + more + " }");
    QVERIFY(list);
    auto *accessible = QAccessible::queryAccessibleInterface(list.get());
    QVERIFY(accessible);
    QCOMPARE(accessible->childCount(), told ? 1 : 0);
    if (told)
        QCOMPARE(accessible->child(0)->role(), QAccessible::ScrollBar);
}

void tst_ScrollbarAccessible::alwaysOff()
{
    const auto list = create("ScrollBar.vertical: ScrollBar { objectName: \"bar\"\n"
                             "policy: ScrollBar.AlwaysOff }");
    QVERIFY(list);
    QVERIFY(bar(list.get())->state().invisible);
}

void tst_ScrollbarAccessible::scrollIndicator()
{
    const auto list = create("ScrollIndicator.vertical: ScrollIndicator { objectName: \"bar\" }");
    QVERIFY(list);
    auto *accessible = bar(list.get());
    QVERIFY(accessible);
    QCOMPARE(accessible->role(), QAccessible::Indicator);
}

void tst_ScrollbarAccessible::ofTheApp()
{
    const auto list = create("ScrollBar.vertical: ScrollBar { objectName: \"bar\"\n"
                             "Accessible.name: \"Songs\"; Accessible.ignored: false\n"
                             "Accessible.role: Accessible.Slider }");
    QVERIFY(list);
    auto *accessible = bar(list.get());
    QVERIFY(accessible);
    QCOMPARE(accessible->text(QAccessible::Name), QStringLiteral("Songs"));
    QCOMPARE(accessible->role(), QAccessible::Slider);
}

QTEST_MAIN(tst_ScrollbarAccessible)

#include "tst_scrollbaraccessible.moc"
