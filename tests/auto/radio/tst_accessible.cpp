// SPDX-License-Identifier: BSD-3-Clause
#include "radio/radiochoice.h"

#include <QtCore/QScopeGuard>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQuickControls2/QQuickStyle>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <memory>

// RadioButton and RadioListTile as assistive technology sees them: a radio button that is
// checked or not (flutter: widgets/raw_radio.dart), whether Qt chooses or the app's model, and
// a press that chooses it or asks. Qt Quick Controls gives a control its role and its name only
// while accessibility is in use, so this is a program of its own that switches it on before
// anything is loaded.
class tst_RadioAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void states_data();
    void states();
    void actions_data();
    void actions();
    void tile();
    void asOnIos_data();
    void asOnIos();
    void nameOfTheApp();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &code);

    QQuickView m_view;
};

void tst_RadioAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_RadioAccessible::create(const QByteArray &code)
{
    QQmlComponent component(m_view.engine());
    // the controls of the style, as an app gets them
    component.setData("import QtQuick\nimport QtQuick.Controls\nimport Material3\n" + code, QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    return item;
}

static QAccessibleInterface *at(const QQuickItem *column, int index)
{
    return QAccessible::queryAccessibleInterface(column->childItems().at(index));
}

static QByteArray pair(const QByteArray &type, bool modelChooses)
{
    const QByteArray name = type == "RadioButton" ? "text" : "width: 300; title";
    QByteArray code = "Column { id: column; property int model: 1; property int asked: -1\n";
    for (const QByteArray index : { "0", "1" }) {
        code += type + " { " + name + ": \"Choice " + index + "\"\n";
        if (modelChooses)
            code += "checkable: false; autoExclusive: false; onClicked: column.asked = " + index
                    + "; checked: column.model === " + index + "\n";
        else
            code += "checked: " + QByteArray(index == "1" ? "true" : "false") + "\n";
        code += "}\n";
    }
    return code + "}";
}

static void addPairs(bool late)
{
    QTest::addColumn<QByteArray>("type");
    QTest::addColumn<bool>("modelChooses");
    QTest::addColumn<bool>("late");
    for (const char *type : { "RadioButton", "RadioListTile" }) {
        for (const bool modelChooses : { false, true }) {
            const char *who = modelChooses ? "the model chooses" : "Qt chooses";
            QTest::addRow("%s, %s", type, who) << QByteArray(type) << modelChooses << false;
            if (late) {
                QTest::addRow("%s, %s, listened to later", type, who)
                        << QByteArray(type) << modelChooses << true;
            }
        }
    }
}

void tst_RadioAccessible::states_data()
{
    addPairs(true);
}

void tst_RadioAccessible::states()
{
    QFETCH(QByteArray, type);
    QFETCH(bool, modelChooses);
    QFETCH(bool, late);
    const auto active = qScopeGuard([] { QAccessible::setActive(true); });
    if (late)
        QAccessible::setActive(false);
    const std::unique_ptr<QQuickItem> column = create(pair(type, modelChooses));
    QVERIFY(column);
    if (late)
        QAccessible::setActive(true);
    for (const int chosen : { 1, 0, 1 }) {
        if (modelChooses)
            column->setProperty("model", chosen);
        else
            column->childItems().at(chosen)->setProperty("checked", true);
        for (int i = 0; i < 2; ++i) {
            const QAccessibleInterface *interface = at(column.get(), i);
            QVERIFY(interface);
            QCOMPARE(interface->role(), QAccessible::RadioButton);
            QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Choice %1").arg(i));
            QVERIFY(interface->state().checkable);
            QCOMPARE(bool(interface->state().checked), i == chosen);
            QVERIFY(interface->state().focusable);
            // one element: neither the picture nor a text is one beside it
            QCOMPARE(interface->childCount(), 0);
        }
    }
    column->setEnabled(false);
    QVERIFY(at(column.get(), 0)->state().disabled);
}

void tst_RadioAccessible::actions_data()
{
    addPairs(false);
}

void tst_RadioAccessible::actions()
{
    QFETCH(QByteArray, type);
    QFETCH(bool, modelChooses);
    for (const QString &action : { QAccessibleActionInterface::pressAction(),
                                   QAccessibleActionInterface::toggleAction() }) {
        const std::unique_ptr<QQuickItem> column = create(pair(type, modelChooses));
        QVERIFY(column);
        QSignalSpy clicked(column->childItems().at(0), SIGNAL(clicked()));
        QAccessibleActionInterface *actions = at(column.get(), 0)->actionInterface();
        QVERIFY(actions);
        QCOMPARE(actions->actionNames().count(action), 1);
        actions->doAction(action);
        QCOMPARE(clicked.size(), 1);
        // chosen, or only asked for
        QCOMPARE(column->property("asked").toInt(), modelChooses ? 0 : -1);
        QCOMPARE(bool(at(column.get(), 0)->state().checked), !modelChooses);
        QCOMPARE(bool(at(column.get(), 1)->state().checked), modelChooses);
        // the binding is alive
        column->setProperty("model", 0);
        QVERIFY(at(column.get(), 0)->state().checked);
        QVERIFY(!at(column.get(), 1)->state().checked);
    }
}

void tst_RadioAccessible::tile()
{
    const std::unique_ptr<QQuickItem> tile =
            create("RadioListTile { width: 300; title: \"Alice\"; subtitle: \"Member\" }");
    QVERIFY(tile);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(tile.get());
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Member"));
    QVERIFY(!interface->state().selected);
    tile->setProperty("selected", true);
    QVERIFY(interface->state().selected);
    QVERIFY(!interface->state().checked);
}

void tst_RadioAccessible::asOnIos_data()
{
    addPairs(true);
}

// What iOS is told: a button that is selected, and nothing of a check (RadioChoice)
void tst_RadioAccessible::asOnIos()
{
    QFETCH(QByteArray, type);
    QFETCH(bool, modelChooses);
    QFETCH(bool, late);
    const auto active = qScopeGuard([] { QAccessible::setActive(true); });
    if (late)
        QAccessible::setActive(false);
    const std::unique_ptr<QQuickItem> column = create(pair(type, modelChooses));
    QVERIFY(column);
    for (int i = 0; i < 2; ++i) {
        auto *choice = column->childItems().at(i)->findChild<Material3::RadioChoice *>();
        QVERIFY(choice);
        choice->setProperty("toldAsSelected", true);
    }
    if (late)
        QAccessible::setActive(true);
    for (const int chosen : { 1, 0, 1 }) {
        if (modelChooses)
            column->setProperty("model", chosen);
        else
            column->childItems().at(chosen)->setProperty("checked", true);
        for (int i = 0; i < 2; ++i) {
            const QAccessibleInterface *interface = at(column.get(), i);
            QCOMPARE(interface->role(), QAccessible::Button);
            QCOMPARE(bool(interface->state().selected), i == chosen);
            QVERIFY(!interface->state().checkable);
        }
    }
}

void tst_RadioAccessible::nameOfTheApp()
{
    for (const char *code : { "RadioButton { text: \"One\"; Accessible.name: \"Own\" }",
                              "RadioListTile { title: \"One\"; Accessible.name: \"Own\" }" }) {
        const std::unique_ptr<QQuickItem> item = create(code);
        QVERIFY(item);
        QCOMPARE(QAccessible::queryAccessibleInterface(item.get())->text(QAccessible::Name),
                 QStringLiteral("Own"));
    }
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_RadioAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_accessible.moc"
