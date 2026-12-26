// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <memory>

// The FloatingActionButton as assistive technology sees it: one button with its label as the
// name (button.dart:433-438). Accessibility is switched on before anything is loaded, as in
// tst_accessible.cpp.
class tst_FloatingActionButtonAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void roleNameAndPress();
    void tooltipIsTheDescription();
    void aButtonWithoutALabelHasItsTextAsTheName();
    void tooltipNamesAButtonWithoutText_data();
    void tooltipNamesAButtonWithoutText();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

void tst_FloatingActionButtonAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(300, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_FloatingActionButtonAccessible::create(const QByteArray &qml)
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

void tst_FloatingActionButtonAccessible::roleNameAndPress()
{
    const std::unique_ptr<QQuickItem> button =
            create("FloatingActionButton { text: \"Create\"; icon.name: \"add\" }");
    QVERIFY(button);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Create"));
    QCOMPARE(interface->text(QAccessible::Description), QString());
    QVERIFY(interface->state().focusable);
    QVERIFY(!interface->state().disabled);
    // neither the line of the label nor the icon nor the shadow is an element of its own
    QCOMPARE(interface->childCount(), 0);

    QSignalSpy clicked(button.get(), SIGNAL(clicked()));
    QVERIFY(interface->actionInterface());
    interface->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(clicked.count(), 1);

    button->setEnabled(false);
    QVERIFY(interface->state().disabled);
}

void tst_FloatingActionButtonAccessible::tooltipIsTheDescription()
{
    const std::unique_ptr<QQuickItem> button =
            create("FloatingActionButton { text: \"Create\"; tooltip: \"Creates one more\" }");
    QVERIFY(button);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
    QVERIFY(interface);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Create"));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Creates one more"));
}

// The regular, the small and the large button show no label; their text is still the name
// Qt gives the button, where the source has nothing but the tooltip
// (floating_action_button.dart:543-545)
void tst_FloatingActionButtonAccessible::aButtonWithoutALabelHasItsTextAsTheName()
{
    const std::unique_ptr<QQuickItem> button =
            create("FloatingActionButton { type: FloatingActionButton.Small; text: \"Create\"; "
                   "icon.name: \"add\"; tooltip: \"Creates one more\" }");
    QVERIFY(button);
    QCOMPARE(button->property("labelItem").value<QQuickItem *>(), nullptr);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Create"));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Creates one more"));
    QCOMPARE(interface->childCount(), 0);
}

void tst_FloatingActionButtonAccessible::tooltipNamesAButtonWithoutText_data()
{
    QTest::addColumn<QByteArray>("type");
    QTest::newRow("regular") << QByteArray("Regular");
    QTest::newRow("small") << QByteArray("Small");
    QTest::newRow("large") << QByteArray("Large");
}

// In the source the tooltip is all that a button with an icon alone says
// (floating_action_button.dart:543-545), so it is the name of one without a text, as it is
// an IconButton's
void tst_FloatingActionButtonAccessible::tooltipNamesAButtonWithoutText()
{
    QFETCH(QByteArray, type);
    const std::unique_ptr<QQuickItem> button =
            create("FloatingActionButton { type: FloatingActionButton." + type
                   + "; icon.name: \"add\"; tooltip: \"Create\" }");
    QVERIFY(button);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Create"));
    QCOMPARE(interface->childCount(), 0);
    // a text comes first
    button->setProperty("text", QStringLiteral("New"));
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("New"));
    button->setProperty("text", QString());
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Create"));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_FloatingActionButtonAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_floatingactionbuttonaccessible.moc"
