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

// The style's CheckBox as assistive technology sees it: a check box named by its text,
// checked for the value true and mixed for the null of a tristate check box
// (checkbox.dart:650-653). Qt Quick Controls gives a control its role and its name only
// while accessibility is in use, so this is a program of its own that switches it on
// before anything is loaded.
class tst_CheckBoxAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void roleNameAndStates();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

void tst_CheckBoxAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(200, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_CheckBoxAccessible::create(const QByteArray &qml)
{
    QQmlComponent component(m_view.engine());
    // The control of the style, as an app gets it
    component.setData("import QtQuick\nimport QtQuick.Controls\n" + qml, QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    return item;
}

void tst_CheckBoxAccessible::roleNameAndStates()
{
    const std::unique_ptr<QQuickItem> checkBox = create("CheckBox { text: \"Remember\" }");
    QVERIFY(checkBox);
    // the style's control, not the fallback's
    QVERIFY(QQmlProperty(checkBox.get(), QStringLiteral("isError")).isValid());
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(checkBox.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::CheckBox);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Remember"));
    QVERIFY(interface->state().checkable);
    QVERIFY(interface->state().focusable);
    QVERIFY(!interface->state().checked);
    QVERIFY(!interface->state().checkStateMixed);
    // the picture is no element beside the check box
    QCOMPARE(interface->childCount(), 0);

    QVERIFY(QQmlProperty::write(checkBox.get(), QStringLiteral("checked"), true));
    QVERIFY(interface->state().checked);

    QVERIFY(QQmlProperty::write(checkBox.get(), QStringLiteral("tristate"), true));
    QVERIFY(QQmlProperty::write(checkBox.get(), QStringLiteral("checkState"),
                                int(Qt::PartiallyChecked)));
    QVERIFY(!interface->state().checked);
    QVERIFY(interface->state().checkStateMixed);

    checkBox->setEnabled(false);
    QVERIFY(interface->state().disabled);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_CheckBoxAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_accessible.moc"
