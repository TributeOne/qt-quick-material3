// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlProperty>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>

#include <memory>

// The message of a Tooltip as assistive technology sees it: the description of its target,
// Qt's counterpart of the tooltip of the source's semantics (tooltip.dart:601-604, 620;
// flutter 3.47.9: widgets/raw_tooltip.dart:866-873), and nothing with
// excludeFromSemantics. The target keeps its own name. Qt Quick Controls gives a control
// its role and its name only while accessibility is in use, so this is a program of its
// own that switches it on before anything is loaded.
class tst_TooltipAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void descriptionOfTheTarget();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

void tst_TooltipAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(360, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_TooltipAccessible::create(const QByteArray &qml)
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

void tst_TooltipAccessible::descriptionOfTheTarget()
{
    const std::unique_ptr<QQuickItem> button = create(
            "OutlinedButton { text: \"Later\"\n"
            "property alias tooltip: tip\n"
            "Tooltip { id: tip; message: \"Later by 0.5 s\" } }");
    QVERIFY(button);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Later"));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Later by 0.5 s"));

    QObject *tooltip = QQmlProperty::read(button.get(), QStringLiteral("tooltip")).value<QObject *>();
    QVERIFY(tooltip);
    QVERIFY(tooltip->setProperty("excludeFromSemantics", true));
    QCOMPARE(interface->text(QAccessible::Description), QString());
    QVERIFY(tooltip->setProperty("excludeFromSemantics", false));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Later by 0.5 s"));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    tst_TooltipAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_tooltipaccessible.moc"
