// SPDX-License-Identifier: BSD-3-Clause
#include "radio/radiochoice.h"

#include <QtCore/QScopeGuard>
#include <QtGui/QGuiApplication>
#include <QtGui/QStyleHints>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlContext>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlProperty>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <memory>

using Material3::RadioChoice;
using Material3::RadioStops;

// The keyboard of a group of radio buttons, for RadioButton and RadioListTile: the arrow keys
// and the one stop of the Tab key (flutter: widgets/radio_group.dart), in the two kinds of
// group, and what the style does to activeFocusOnTab for it.
class tst_RadioChoice : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();

    void readingOrder_data();
    void readingOrder();
    void arrows_data();
    void arrows();
    void arrowsInReadingOrder();
    void arrowsMirrored();
    void arrowsSkipTheDisabled();
    void arrowsOutsideOfAGroup_data();
    void arrowsOutsideOfAGroup();
    void arrowsAskTheModel();
    void arrowsTakeTheButtonAway();
    void arrowsOfTheApp();

    void oneStop_data();
    void oneStop();
    void everyTileIsAStop();
    void theFocusedOneIsNoTrap();
    void disabledChoiceIsNoStop();
    void groupsAreApart();
    void buttonsOfAList();

    void valueOfTheApp();
    void valueOfTheAppOnTheWay();
    void leavesItsGroup();
    void otherWindow();
    void popup();
    void lastOneGoes();
    void tabTakenByAnother();

private:
    QQuickItem *load(const QByteArray &code);
    QQuickItem *item(const char *name) const;
    bool checked(const char *name) const { return item(name)->property("checked").toBool(); }
    void press(Qt::Key key, Qt::KeyboardModifiers modifiers = {});
    QString focus() const;
    QStringList stops(Qt::Key key, int count);

    QQuickView m_view;
    std::unique_ptr<QQuickItem> m_root;
};

void tst_RadioChoice::initTestCase()
{
    m_view.resize(400, 400);
    m_view.show();
    m_view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&m_view));
    // what the system lets the Tab key reach is no matter here
    QGuiApplication::styleHints()->setTabFocusBehavior(Qt::TabFocusAllControls);
}

void tst_RadioChoice::cleanup()
{
    m_root.reset();
}

// The code between a first and a last stop
QQuickItem *tst_RadioChoice::load(const QByteArray &code)
{
    m_root.reset();
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport QtQuick.Controls\nimport Material3\n"
                      "FocusScope { id: root; width: 400; height: 400; focus: true\n"
                      "component Stop: Item { activeFocusOnTab: true; width: 10; height: 10 }\n"
                      "Stop { objectName: \"before\" }\n"
                              + code
                              + "\nStop { objectName: \"after\"; y: 390 } }",
                      QUrl());
    m_root.reset(qobject_cast<QQuickItem *>(component.create()));
    if (!m_root) {
        qWarning().noquote() << component.errorString();
        return nullptr;
    }
    m_root->setParentItem(m_view.contentItem());
    // positioners
    m_view.grabWindow();
    return m_root.get();
}

static QQuickItem *findIn(QQuickItem *item, const QString &name)
{
    if (item->objectName() == name)
        return item;
    const auto children = item->childItems();
    for (QQuickItem *child : children) {
        if (QQuickItem *found = findIn(child, name))
            return found;
    }
    return nullptr;
}

QQuickItem *tst_RadioChoice::item(const char *name) const
{
    QQuickItem *found = findIn(m_view.contentItem(), QString::fromLatin1(name));
    if (!found)
        qFatal("no item %s", name);
    return found;
}

void tst_RadioChoice::press(Qt::Key key, Qt::KeyboardModifiers modifiers)
{
    QTest::keyClick(&m_view, key, modifiers);
}

QString tst_RadioChoice::focus() const
{
    const QQuickItem *focused = m_view.activeFocusItem();
    return focused ? focused->objectName() : QString();
}

// Where the focus goes with so many presses of a key
QStringList tst_RadioChoice::stops(Qt::Key key, int count)
{
    QStringList names;
    for (int i = 0; i < count; ++i) {
        press(key);
        names << focus();
    }
    return names;
}

// How the buttons of a group are written
struct Kind
{
    const char *name;
    QByteArray type;
    QByteArray group;
};

static QList<Kind> kinds()
{
    return { { "RadioButton", "RadioButton", {} },
             { "RadioListTile", "RadioListTile", {} },
             { "RadioButton, ButtonGroup", "RadioButton", "ButtonGroup.group: buttons;" },
             { "RadioListTile, ButtonGroup", "RadioListTile", "ButtonGroup.group: buttons;" } };
}

static void addKinds()
{
    QTest::addColumn<QByteArray>("code");
    for (const Kind &kind : kinds()) {
        // with a ButtonGroup each has a parent of its own
        QByteArray code = "ButtonGroup { id: buttons }\nColumn {\n";
        for (int i = 0; i < 4; ++i) {
            code += (kind.group.isEmpty() ? "" : "Item { width: 100; height: 50; ") + kind.type
                    + " { objectName: \"r" + QByteArray::number(i) + "\"; width: 100; " + kind.group
                    + " }" + (kind.group.isEmpty() ? "\n" : " }\n");
        }
        QTest::newRow(kind.name) << code + "}";
    }
}

void tst_RadioChoice::readingOrder_data()
{
    QTest::addColumn<QList<QRectF>>("places");
    QTest::addColumn<bool>("mirrored");
    QTest::addColumn<QList<int>>("order");
    using Places = QList<QRectF>;
    QTest::newRow("none") << Places() << false << QList<int>();
    QTest::newRow("column") << Places { { 0, 80, 10, 10 }, { 0, 0, 10, 10 }, { 0, 40, 10, 10 } }
                            << false << QList<int> { 1, 2, 0 };
    const Places grid { { 50, 0, 40, 40 }, { 0, 0, 40, 40 },
                        { 50, 50, 40, 40 }, { 0, 50, 40, 40 } };
    QTest::newRow("grid") << grid << false << QList<int> { 1, 0, 3, 2 };
    QTest::newRow("grid, mirrored") << grid << true << QList<int> { 0, 1, 2, 3 };
    // what reaches into the line of the topmost one is in it, and the line is that of the
    // topmost one of those left (flutter: widgets/focus_traversal.dart:1634-1670)
    QTest::newRow("stairs") << Places { { 60, 0, 20, 20 }, { 30, 15, 20, 20 }, { 0, 30, 20, 20 } }
                            << false << QList<int> { 1, 0, 2 };
    QTest::newRow("touching") << Places { { 60, 0, 20, 20 }, { 0, 20, 20, 20 } } << false
                              << QList<int> { 0, 1 };
    QTest::newRow("one place") << Places { { 0, 0, 9, 9 }, { 0, 0, 9, 9 } } << false
                               << QList<int> { 0, 1 };
}

void tst_RadioChoice::readingOrder()
{
    QFETCH(QList<QRectF>, places);
    QFETCH(bool, mirrored);
    QTEST(RadioChoice::readingOrder(places, mirrored), "order");
}

void tst_RadioChoice::arrows_data()
{
    addKinds();
}

// The next and the previous one, around the ends, chosen and with the focus, which shows
// (flutter: widgets/radio_group.dart:90-95, 170-206)
void tst_RadioChoice::arrows()
{
    QFETCH(QByteArray, code);
    QVERIFY(load(code));
    QSignalSpy toggled(item("r1"), SIGNAL(toggled()));
    QSignalSpy clicked(item("r1"), SIGNAL(clicked()));
    item("r0")->forceActiveFocus(Qt::TabFocusReason);
    const std::pair<Qt::Key, const char *> way[] = {
        { Qt::Key_Down, "r1" }, { Qt::Key_Right, "r2" }, { Qt::Key_Down, "r3" },
        { Qt::Key_Down, "r0" }, { Qt::Key_Up, "r3" },    { Qt::Key_Left, "r2" },
        { Qt::Key_Up, "r1" },
    };
    for (const auto &[key, name] : way) {
        // as the arrow keys come on macOS
        press(key, key == Qt::Key_Up ? Qt::KeypadModifier : Qt::NoModifier);
        QCOMPARE(focus(), QString::fromLatin1(name));
        QVERIFY(item(name)->property("visualFocus").toBool());
        for (const char *other : { "r0", "r1", "r2", "r3" })
            QCOMPARE(checked(other), qstrcmp(other, name) == 0);
    }
    QCOMPARE(toggled.size(), 2);
    QCOMPARE(clicked.size(), 2);
    // with a modifier it is another key
    press(Qt::Key_Down, Qt::ShiftModifier);
    press(Qt::Key_Down, Qt::AltModifier);
    QCOMPARE(focus(), QStringLiteral("r1"));
}

void tst_RadioChoice::arrowsInReadingOrder()
{
    // declared from the last to the first
    QVERIFY(load("Item { width: 200; height: 100\n"
                 "RadioButton { objectName: \"d\"; x: 60; y: 50 }\n"
                 "RadioButton { objectName: \"c\"; x: 0; y: 50 }\n"
                 "RadioButton { objectName: \"b\"; x: 60; y: 0 }\n"
                 "RadioButton { objectName: \"a\"; x: 0; y: 0 } }"));
    item("a")->forceActiveFocus(Qt::TabFocusReason);
    QCOMPARE(stops(Qt::Key_Right, 4), QStringList({ "b", "c", "d", "a" }));
}

// Left is the previous one in a mirrored layout too, which lies on the right
// (flutter: widgets/radio_group.dart:91)
void tst_RadioChoice::arrowsMirrored()
{
    QVERIFY(load("Row { LayoutMirroring.enabled: true; LayoutMirroring.childrenInherit: true\n"
                 "RadioButton { objectName: \"a\" }\n"
                 "RadioButton { objectName: \"b\" }\n"
                 "RadioButton { objectName: \"c\" } }"));
    QVERIFY(item("a")->x() > item("c")->x());
    item("a")->forceActiveFocus(Qt::TabFocusReason);
    QCOMPARE(stops(Qt::Key_Right, 3), QStringList({ "b", "c", "a" }));
    QCOMPARE(stops(Qt::Key_Left, 1), QStringList({ "c" }));
}

void tst_RadioChoice::arrowsSkipTheDisabled()
{
    QVERIFY(load("Column { RadioButton { objectName: \"r0\" }\n"
                 "RadioButton { objectName: \"r1\"; enabled: false }\n"
                 "RadioButton { objectName: \"r2\"; visible: false }\n"
                 "RadioButton { objectName: \"r3\" } }"));
    item("r0")->forceActiveFocus(Qt::TabFocusReason);
    press(Qt::Key_Down);
    QCOMPARE(focus(), QStringLiteral("r3"));
    press(Qt::Key_Down);
    QCOMPARE(focus(), QStringLiteral("r0"));
    QVERIFY(checked("r0"));
    // the only one left is chosen (flutter: widgets/radio_group.dart:199-204)
    item("r3")->setEnabled(false);
    item("r0")->setProperty("autoExclusive", true);
    item("r0")->setProperty("checked", false);
    press(Qt::Key_Down);
    QVERIFY(checked("r0"));
}

void tst_RadioChoice::arrowsOutsideOfAGroup_data()
{
    QTest::addColumn<QByteArray>("code");
    QTest::newRow("alone") << QByteArray("RadioButton { objectName: \"r0\" }");
    QTest::newRow("the app's model chooses")
            << QByteArray("Column { property int model: 0; id: column\n"
                          "RadioListTile { objectName: \"r0\"; checkable: false\n"
                          "autoExclusive: false; checked: column.model === 0 }\n"
                          "RadioListTile { objectName: \"r1\"; checkable: false\n"
                          "autoExclusive: false; checked: column.model === 1 } }");
}

// The key goes on to what is around the button
void tst_RadioChoice::arrowsOutsideOfAGroup()
{
    QFETCH(QByteArray, code);
    QVERIFY(load("property int keys: 0; Keys.onDownPressed: ++root.keys\n" + code));
    QSignalSpy clicked(item("r0"), SIGNAL(clicked()));
    item("r0")->forceActiveFocus(Qt::TabFocusReason);
    press(Qt::Key_Down);
    QCOMPARE(focus(), QStringLiteral("r0"));
    QCOMPARE(m_root->property("keys").toInt(), 1);
    QCOMPARE(clicked.size(), 0);
}

// With a ButtonGroup an arrow key asks as a tap does, and moves the focus whatever the answer is
void tst_RadioChoice::arrowsAskTheModel()
{
    QVERIFY(load("property int model: 0; property int asked: -1\n"
                 "ButtonGroup { id: buttons }\n"
                 "Column { Repeater { model: 3\n"
                 "RadioListTile { required property int index; objectName: \"r\" + index\n"
                 "checkable: false; autoExclusive: false; ButtonGroup.group: buttons\n"
                 "checked: root.model === index; onClicked: root.asked = index } } }"));
    item("r0")->forceActiveFocus(Qt::TabFocusReason);
    press(Qt::Key_Down);
    QCOMPARE(m_root->property("asked").toInt(), 1);
    QCOMPARE(focus(), QStringLiteral("r1"));
    QVERIFY(checked("r0") && !checked("r1"));
    m_root->setProperty("model", 1);
    QVERIFY(!checked("r0") && checked("r1"));
    press(Qt::Key_Down);
    press(Qt::Key_Down);
    QCOMPARE(m_root->property("asked").toInt(), 0);
    QVERIFY(checked("r1"));
    m_root->setProperty("model", 0);
    QVERIFY(checked("r0") && !checked("r1") && !checked("r2"));
}

void tst_RadioChoice::arrowsTakeTheButtonAway()
{
    QVERIFY(load("ButtonGroup { id: buttons }\n"
                 "Column { RadioButton { objectName: \"r0\"; ButtonGroup.group: buttons }\n"
                 "Loader { id: loader; sourceComponent: RadioButton { objectName: \"r1\"\n"
                 "ButtonGroup.group: buttons; onClicked: loader.active = false } } }"));
    const QPointer<QQuickItem> gone(item("r1"));
    item("r0")->forceActiveFocus(Qt::TabFocusReason);
    press(Qt::Key_Down);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!gone);
    QCOMPARE(RadioStops::of(&m_view)->choices().size(), 1);
    press(Qt::Key_Down);
    QCOMPARE(stops(Qt::Key_Tab, 1), QStringList({ "after" }));
}

void tst_RadioChoice::arrowsOfTheApp()
{
    QVERIFY(load("property int own: 0\n"
                 "Column { RadioButton { objectName: \"r0\"; Keys.onDownPressed: ++root.own }\n"
                 "RadioButton { objectName: \"r1\" } }"));
    item("r0")->forceActiveFocus(Qt::TabFocusReason);
    press(Qt::Key_Down);
    QCOMPARE(m_root->property("own").toInt(), 1);
    QCOMPARE(focus(), QStringLiteral("r0"));
    press(Qt::Key_Right);
    QCOMPARE(focus(), QStringLiteral("r1"));
}

void tst_RadioChoice::oneStop_data()
{
    addKinds();
}

// The chosen one, or the first one while none is chosen, in both directions
// (flutter: widgets/radio_group.dart:343-386)
void tst_RadioChoice::oneStop()
{
    QFETCH(QByteArray, code);
    QVERIFY(load(code));
    item("before")->forceActiveFocus();
    QCOMPARE(stops(Qt::Key_Tab, 3), QStringList({ "r0", "after", "before" }));
    QCOMPARE(stops(Qt::Key_Backtab, 3), QStringList({ "after", "r0", "before" }));
    item("r2")->setProperty("checked", true);
    QCOMPARE(stops(Qt::Key_Tab, 3), QStringList({ "r2", "after", "before" }));
    QVERIFY(checked("r2"));
    QCOMPARE(stops(Qt::Key_Backtab, 3), QStringList({ "after", "r2", "before" }));
    // the keys move the choice, and Tab leaves from there
    press(Qt::Key_Tab);
    press(Qt::Key_Down);
    QCOMPARE(focus(), QStringLiteral("r3"));
    QCOMPARE(stops(Qt::Key_Tab, 3), QStringList({ "after", "before", "r3" }));
    // a button that was left out says so nowhere
    for (const char *name : { "r0", "r1", "r2", "r3" })
        QCOMPARE(item(name)->focusPolicy(), Qt::TabFocus);
    QCoreApplication::processEvents();
    for (const char *name : { "r0", "r1", "r2", "r3" })
        QVERIFY(item(name)->activeFocusOnTab());
}

void tst_RadioChoice::everyTileIsAStop()
{
    QVERIFY(load("property int model: 1\n"
                 "Column { Repeater { model: 3\n"
                 "RadioListTile { required property int index; objectName: \"r\" + index\n"
                 "checkable: false; autoExclusive: false; checked: root.model === index } } }"));
    item("before")->forceActiveFocus();
    QCOMPARE(stops(Qt::Key_Tab, 4), QStringList({ "r0", "r1", "r2", "after" }));
}

// A button that has the focus and is not chosen keeps its place in the order; the chosen one
// stays a stop (flutter: widgets/radio_group.dart:375-384)
void tst_RadioChoice::theFocusedOneIsNoTrap()
{
    QVERIFY(load("Column { RadioButton { objectName: \"r0\" }\n"
                 "RadioButton { objectName: \"r1\" }\n"
                 "RadioButton { objectName: \"r2\"; checked: true }\n"
                 "RadioButton { objectName: \"r3\" } }"));
    item("r1")->forceActiveFocus(Qt::TabFocusReason);
    press(Qt::Key_Backtab);
    QCOMPARE(focus(), QStringLiteral("before"));
    item("r1")->forceActiveFocus(Qt::TabFocusReason);
    QCOMPARE(stops(Qt::Key_Tab, 2), QStringList({ "r2", "after" }));
    item("r3")->forceActiveFocus(Qt::TabFocusReason);
    QCOMPARE(stops(Qt::Key_Tab, 1), QStringList({ "after" }));
}

void tst_RadioChoice::disabledChoiceIsNoStop()
{
    QVERIFY(load("Column { RadioButton { objectName: \"r0\"; enabled: false }\n"
                 "RadioButton { objectName: \"r1\" }\n"
                 "RadioButton { objectName: \"r2\"; checked: true; enabled: false }\n"
                 "RadioButton { objectName: \"r3\" } }"));
    item("before")->forceActiveFocus();
    QCOMPARE(stops(Qt::Key_Tab, 2), QStringList({ "r1", "after" }));
}

// Two groups, one of them over two parents, have a stop each, and arrow keys stay in theirs
void tst_RadioChoice::groupsAreApart()
{
    QVERIFY(load("ButtonGroup { id: buttons }\n"
                 "Column { Column { RadioButton { objectName: \"a0\" }\n"
                 "RadioButton { objectName: \"b0\"; ButtonGroup.group: buttons }\n"
                 "RadioButton { objectName: \"a1\" } }\n"
                 "RadioButton { objectName: \"b1\"; ButtonGroup.group: buttons; checked: true }\n"
                 "}"));
    item("before")->forceActiveFocus();
    QCOMPARE(stops(Qt::Key_Tab, 3), QStringList({ "a0", "b1", "after" }));
    item("a0")->forceActiveFocus(Qt::TabFocusReason);
    QCOMPARE(stops(Qt::Key_Down, 2), QStringList({ "a1", "a0" }));
    QVERIFY(checked("b1"));
    item("b0")->forceActiveFocus(Qt::TabFocusReason);
    QCOMPARE(stops(Qt::Key_Down, 2), QStringList({ "b1", "b0" }));
    QVERIFY(checked("a0") && checked("b0"));
}

// A ButtonGroup that has the buttons by its list: they are a group by their parent
// (radiochoice.h)
void tst_RadioChoice::buttonsOfAList()
{
    QVERIFY(load("ButtonGroup { buttons: column.children }\n"
                 "Column { id: column; RadioButton { objectName: \"r0\" }\n"
                 "RadioButton { objectName: \"r1\"; checked: true }\n"
                 "RadioButton { objectName: \"r2\" } }"));
    item("before")->forceActiveFocus();
    QCOMPARE(stops(Qt::Key_Tab, 2), QStringList({ "r1", "after" }));
    item("r1")->forceActiveFocus(Qt::TabFocusReason);
    QCOMPARE(stops(Qt::Key_Down, 2), QStringList({ "r2", "r0" }));
    QVERIFY(checked("r0") && !checked("r1") && !checked("r2"));
}

// A button its app keeps out of the Tab key stays out, whether it says so at the start, later
// or through a binding, and is in again when the app says so
void tst_RadioChoice::valueOfTheApp()
{
    QVERIFY(load("property bool reachable: true\n"
                 "Column { RadioButton { objectName: \"r0\"; activeFocusOnTab: false }\n"
                 "RadioButton { objectName: \"r1\"; activeFocusOnTab: root.reachable }\n"
                 "RadioButton { objectName: \"r2\" }\n"
                 "RadioButton { objectName: \"r3\"; focusPolicy: Qt.NoFocus } }"));
    const auto expect = [this](const QList<bool> &values) {
        QCoreApplication::processEvents();
        for (int i = 0; i < 4; ++i) {
            const QByteArray name = "r" + QByteArray::number(i);
            QCOMPARE(item(name.constData())->activeFocusOnTab(), values.at(i));
        }
    };
    item("before")->forceActiveFocus();
    QCOMPARE(stops(Qt::Key_Tab, 2), QStringList({ "r1", "after" }));
    expect({ false, true, true, false });

    // a binding that changes while another button is the stop, and so this one is left out
    item("r2")->setProperty("checked", true);
    QCOMPARE(stops(Qt::Key_Tab, 2), QStringList({ "before", "r2" }));
    QCoreApplication::processEvents();
    m_root->setProperty("reachable", false);
    QCOMPARE(stops(Qt::Key_Tab, 3), QStringList({ "after", "before", "r2" }));
    expect({ false, false, true, false });
    item("r2")->setProperty("checked", false);
    item("r2")->setEnabled(false);
    item("before")->forceActiveFocus();
    QCOMPARE(stops(Qt::Key_Tab, 1), QStringList({ "after" }));
    m_root->setProperty("reachable", true);
    expect({ false, true, true, false });
    QCOMPARE(stops(Qt::Key_Backtab, 1), QStringList({ "r1" }));

    // the chosen one is out: the first of the others stands for it
    item("r0")->setProperty("checked", true);
    item("r2")->setEnabled(true);
    item("before")->forceActiveFocus();
    QCOMPARE(stops(Qt::Key_Tab, 2), QStringList({ "r1", "after" }));
    item("r0")->setActiveFocusOnTab(true);
    item("before")->forceActiveFocus();
    QCOMPARE(stops(Qt::Key_Tab, 2), QStringList({ "r0", "after" }));
    expect({ true, true, true, false });
}

// A binding that follows the focus changes while the window works the Tab key off, when the
// button is left out
void tst_RadioChoice::valueOfTheAppOnTheWay()
{
    QVERIFY(load("Column { RadioButton { id: first; objectName: \"r0\"; checked: true }\n"
                 "RadioButton { objectName: \"r1\"; activeFocusOnTab: !first.activeFocus } }"));
    item("before")->forceActiveFocus();
    press(Qt::Key_Tab);
    QCOMPARE(focus(), QStringLiteral("r0"));
    QCoreApplication::processEvents();
    QVERIFY(!item("r1")->activeFocusOnTab());
    press(Qt::Key_Tab);
    QCOMPARE(focus(), QStringLiteral("after"));
    QCoreApplication::processEvents();
    QVERIFY(item("r1")->activeFocusOnTab());
}

// A button that leaves its group, or is the last of it, is a stop again
void tst_RadioChoice::leavesItsGroup()
{
    QVERIFY(load("property bool grouped: true\n"
                 "ButtonGroup { id: buttons }\n"
                 "Item { id: other; objectName: \"other\"; y: 300; width: 100; height: 50 }\n"
                 "Column { Item { width: 50; height: 50\n"
                 "RadioButton { objectName: \"r0\"; ButtonGroup.group: buttons; checked: true } }\n"
                 "Item { width: 50; height: 50; RadioButton { objectName: \"r1\";"
                 " ButtonGroup.group: root.grouped ? buttons : null } }\n"
                 "Item { objectName: \"home\"; width: 50; height: 100\n"
                 "RadioButton { objectName: \"s0\"; checked: true }\n"
                 "RadioButton { objectName: \"s1\"; y: 50 } } }"));
    item("before")->forceActiveFocus();
    QCOMPARE(stops(Qt::Key_Tab, 3), QStringList({ "r0", "s0", "after" }));
    m_root->setProperty("grouped", false);
    press(Qt::Key_Tab);
    QCOMPARE(stops(Qt::Key_Tab, 4), QStringList({ "r0", "r1", "s0", "after" }));
    m_root->setProperty("grouped", true);
    press(Qt::Key_Tab);
    QCOMPARE(stops(Qt::Key_Tab, 3), QStringList({ "r0", "s0", "after" }));
    // to another parent, and back
    item("s1")->setParentItem(item("other"));
    press(Qt::Key_Tab);
    QCOMPARE(stops(Qt::Key_Tab, 4), QStringList({ "s1", "r0", "s0", "after" }));
    item("s1")->setParentItem(item("home"));
    press(Qt::Key_Tab);
    QCOMPARE(stops(Qt::Key_Tab, 3), QStringList({ "r0", "s0", "after" }));
    // the only one
    item("s0")->setParentItem(nullptr);
    press(Qt::Key_Tab);
    QCOMPARE(stops(Qt::Key_Tab, 3), QStringList({ "r0", "s1", "after" }));
}

void tst_RadioChoice::otherWindow()
{
    QVERIFY(load("Column { objectName: \"home\"\n"
                 "RadioButton { objectName: \"r0\"; checked: true }\n"
                 "RadioButton { objectName: \"r1\" }\n"
                 "RadioButton { objectName: \"r2\" } }"));
    QQuickItem *first = item("r0");
    QQuickItem *second = item("r1");
    QQuickWindow window;
    window.resize(200, 200);
    window.show();
    window.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    QQuickItem place;
    place.setParentItem(window.contentItem());
    first->setParentItem(&place);
    second->setParentItem(&place);
    const auto restore = qScopeGuard([&] {
        first->setParentItem(item("home"));
        second->setParentItem(item("home"));
    });
    // a stop for both in their window, around the ends
    QTest::keyClick(&window, Qt::Key_Tab);
    QCOMPARE(window.activeFocusItem(), first);
    QTest::keyClick(&window, Qt::Key_Tab);
    QCOMPARE(window.activeFocusItem(), first);
    QTest::keyClick(&window, Qt::Key_Down);
    QCOMPARE(window.activeFocusItem(), second);
    QVERIFY(!first->property("checked").toBool());
    // and the one that stayed has its own
    m_view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&m_view));
    item("before")->forceActiveFocus();
    QCOMPARE(stops(Qt::Key_Tab, 2), QStringList({ "r2", "after" }));
    QCOMPARE(RadioStops::of(&window)->choices().size(), 2);
    QCOMPARE(RadioStops::of(&m_view)->choices().size(), 1);
}

void tst_RadioChoice::popup()
{
    QVERIFY(load("property alias popup: popup\n"
                 "Column { RadioButton { objectName: \"r0\" }\n"
                 "RadioButton { objectName: \"r1\" } }\n"
                 "Popup { id: popup; modal: true; focus: true; popupType: Popup.Item\n"
                 "contentItem: Column { RadioListTile { objectName: \"p0\"; title: \"0\" }\n"
                 "RadioListTile { objectName: \"p1\"; title: \"1\"; checked: true }\n"
                 "RadioListTile { objectName: \"p2\"; title: \"2\" }\n"
                 "Stop { objectName: \"p3\" } } }"));
    auto *popup = m_root->property("popup").value<QObject *>();
    QVERIFY(QMetaObject::invokeMethod(popup, "open"));
    QTRY_VERIFY(popup->property("opened").toBool());
    QCOMPARE(stops(Qt::Key_Tab, 3), QStringList({ "p1", "p3", "p1" }));
    QCOMPARE(stops(Qt::Key_Down, 2), QStringList({ "p2", "p0" }));
    QCOMPARE(stops(Qt::Key_Backtab, 2), QStringList({ "p3", "p0" }));
    QVERIFY(!checked("r0") && !checked("r1"));
    QVERIFY(QMetaObject::invokeMethod(popup, "close"));
    QTRY_VERIFY(!popup->property("visible").toBool());
}

// Nothing of the radio buttons stays in the window's way when there is none any more
void tst_RadioChoice::lastOneGoes()
{
    QVERIFY(load("Column { RadioButton { objectName: \"r0\" }\n"
                 "RadioButton { objectName: \"r1\" } }"));
    RadioStops *stops = RadioStops::of(&m_view);
    QCOMPARE(stops->choices().size(), 2);
    QVERIFY(stops->isWatching());
    delete item("r0");
    QCOMPARE(stops->choices().size(), 1);
    QVERIFY(stops->isWatching());
    press(Qt::Key_Tab);
    delete item("r1");
    QVERIFY(stops->choices().isEmpty());
    QVERIFY(!stops->isWatching());
    press(Qt::Key_Tab);
    // and again
    QVERIFY(load("Column { RadioButton { objectName: \"r0\" }\n"
                 "RadioButton { objectName: \"r1\" } }"));
    QCOMPARE(RadioStops::of(&m_view), stops);
    QVERIFY(stops->isWatching());
    item("before")->forceActiveFocus();
    QCOMPARE(this->stops(Qt::Key_Tab, 2), QStringList({ "r0", "after" }));
}

// A Tab key that a text field or a shortcut takes for itself moves no focus, and leaves the
// buttons as they were
void tst_RadioChoice::tabTakenByAnother()
{
    QVERIFY(load("property int shortcuts: 0\n"
                 "TextArea { objectName: \"area\"; y: 200; width: 200; height: 100 }\n"
                 "Item { objectName: \"greedy\"\n"
                 "Keys.onShortcutOverride: event => event.accepted = event.key === Qt.Key_Tab\n"
                 "Keys.onTabPressed: event => event.accepted = true }\n"
                 "Shortcut { id: shortcut; sequence: \"Tab\"; enabled: false;"
                 " onActivated: ++root.shortcuts }\n"
                 "property alias shortcutEnabled: shortcut.enabled\n"
                 "Column { RadioButton { objectName: \"r0\" }\n"
                 "RadioButton { objectName: \"r1\"; checked: true } }"));
    for (const char *name : { "area", "greedy" }) {
        item(name)->forceActiveFocus();
        press(Qt::Key_Tab);
        QCOMPARE(focus(), QString::fromLatin1(name));
        QCoreApplication::processEvents();
        QVERIFY(item("r0")->activeFocusOnTab() && item("r1")->activeFocusOnTab());
    }
    QCOMPARE(item("area")->property("text").toString(), QStringLiteral("\t"));
    m_root->setProperty("shortcutEnabled", true);
    item("before")->forceActiveFocus();
    press(Qt::Key_Tab);
    QCOMPARE(m_root->property("shortcuts").toInt(), 1);
    QCOMPARE(focus(), QStringLiteral("before"));
    m_root->setProperty("shortcutEnabled", false);
    item("after")->forceActiveFocus();
    QCOMPARE(stops(Qt::Key_Backtab, 1), QStringList({ "r1" }));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    tst_RadioChoice test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_radiochoice.moc"
