// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlProperty>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>

#include <memory>

// The buttons as assistive technology sees them. Qt Quick Controls gives a control its
// role and its name only while accessibility is in use, so this is a program of its own
// that switches it on before anything is loaded.
class tst_ButtonsAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void roleAndName_data();
    void roleAndName();
    void toggleIconButton();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

void tst_ButtonsAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(300, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_ButtonsAccessible::create(const QByteArray &qml)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n" + qml, QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    return item;
}

void tst_ButtonsAccessible::roleAndName_data()
{
    QTest::addColumn<QByteArray>("qml");

    QTest::newRow("text") << QByteArray("TextButton { text: \"Save\"; icon.name: \"add\" }");
    QTest::newRow("filled") << QByteArray("FilledButton { text: \"Save\" }");
    QTest::newRow("tonal") << QByteArray("FilledButton { text: \"Save\"; tonal: true }");
    QTest::newRow("outlined") << QByteArray("OutlinedButton { text: \"Save\" }");
    // the text of an icon button is its name and nothing else
    QTest::newRow("icon") << QByteArray("IconButton { text: \"Save\"; icon.name: \"add\" }");
}

void tst_ButtonsAccessible::roleAndName()
{
    QFETCH(QByteArray, qml);

    const std::unique_ptr<QQuickItem> button = create(qml);
    QVERIFY(button);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Save"));
    QVERIFY(interface->state().focusable);
    QVERIFY(!interface->state().disabled);
    QVERIFY(!interface->state().checkable);
    // neither the line of the label nor the icon is an element beside the button
    QCOMPARE(interface->childCount(), 0);

    button->setEnabled(false);
    QVERIFY(interface->state().disabled);
}

void tst_ButtonsAccessible::toggleIconButton()
{
    const std::unique_ptr<QQuickItem> button = create(
            "IconButton { text: \"Bookmark\"; icon.name: \"bookmark_border\"\n"
            "selectedIcon: \"bookmark\"; checkable: true }");
    QVERIFY(button);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
    QVERIFY(interface);
    // the source marks its toggle button as a button that is selected or not
    // (icon_button.dart:1025); Qt Quick Controls would make it a check box
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Bookmark"));
    QVERIFY(interface->state().checkable);
    QVERIFY(!interface->state().checked);
    QVERIFY(!interface->state().selected);
    QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checked"), true));
    QVERIFY(interface->state().checked);
    QVERIFY(interface->state().selected);
    QCOMPARE(interface->role(), QAccessible::Button);
    QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checked"), false));
    QVERIFY(!interface->state().selected);

    // a button that is not checkable is never selected
    QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checked"), true));
    QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checkable"), false));
    QVERIFY(!interface->state().selected);
    QCOMPARE(interface->role(), QAccessible::Button);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_ButtonsAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_accessible.moc"
