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

// A SplitButton as assistive technology sees it: two buttons (Role.Button, compose material3:
// SplitButton.kt:704, 786, 912), the leading one named by its label and the trailing one by
// trailingText; a checkable trailing button is a button that is selected or not, as an
// IconButton of the style is, where Qt Quick Controls would make it a check box; the whole is
// no element (the origin's is a layout, SplitButton.kt:126-145). Qt Quick Controls gives a
// control its role and its name only while accessibility is in use, so this is a program of
// its own that switches it on before anything is loaded.
class tst_SplitButtonAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void twoButtons_data();
    void twoButtons();
    void checkableTrailingButton();
    void noTrailingText();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

void tst_SplitButtonAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_SplitButtonAccessible::create(const QByteArray &qml)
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

static QAccessibleInterface *interfaceOf(const QQuickItem *button, const char *part)
{
    return QAccessible::queryAccessibleInterface(button->property(part).value<QQuickItem *>());
}

void tst_SplitButtonAccessible::twoButtons_data()
{
    QTest::addColumn<QByteArray>("more");

    QTest::newRow("filled") << QByteArray();
    QTest::newRow("tonal") << QByteArray("variant: SplitButton.Tonal; ");
    QTest::newRow("elevated") << QByteArray("variant: SplitButton.Elevated; ");
    QTest::newRow("outlined") << QByteArray("variant: SplitButton.Outlined; ");
    QTest::newRow("large") << QByteArray("sizeVariant: ButtonSizeVariant.Large; ");
    QTest::newRow("expressive") << QByteArray("Theme.styleVariant: Theme.Material3Expressive; ");
}

void tst_SplitButtonAccessible::twoButtons()
{
    QFETCH(QByteArray, more);

    const std::unique_ptr<QQuickItem> button =
            create("SplitButton { " + more
                   + "text: \"Send\"; iconName: \"send\"\n"
                     "trailingIconName: \"keyboard_arrow_down\"; trailingText: \"More ways\" }");
    QVERIFY(button);
    QAccessibleInterface *leading = interfaceOf(button.get(), "leadingItem");
    QAccessibleInterface *trailing = interfaceOf(button.get(), "trailingItem");
    QVERIFY(leading && trailing);
    QCOMPARE(leading->role(), QAccessible::Button);
    QCOMPARE(leading->text(QAccessible::Name), QStringLiteral("Send"));
    QCOMPARE(trailing->role(), QAccessible::Button);
    QCOMPARE(trailing->text(QAccessible::Name), QStringLiteral("More ways"));
    for (QAccessibleInterface *interface : { leading, trailing }) {
        QVERIFY(interface->state().focusable);
        QVERIFY(!interface->state().disabled);
        QVERIFY(!interface->state().checkable);
        QVERIFY(!interface->state().selected);
        // neither the label nor an icon is an element beside the button
        QCOMPARE(interface->childCount(), 0);
    }
    // the whole is no element between the window and the two
    QAccessibleInterface *own = QAccessible::queryAccessibleInterface(button.get());
    QVERIFY(!own);

    button->setEnabled(false);
    QVERIFY(leading->state().disabled);
    QVERIFY(trailing->state().disabled);
}

void tst_SplitButtonAccessible::checkableTrailingButton()
{
    const std::unique_ptr<QQuickItem> button =
            create("SplitButton { text: \"Send\"; checkable: true\n"
                   "trailingIconName: \"keyboard_arrow_down\"; trailingText: \"More ways\" }");
    QVERIFY(button);
    QAccessibleInterface *leading = interfaceOf(button.get(), "leadingItem");
    QAccessibleInterface *trailing = interfaceOf(button.get(), "trailingItem");
    QVERIFY(leading && trailing);
    QCOMPARE(trailing->role(), QAccessible::Button);
    QCOMPARE(trailing->text(QAccessible::Name), QStringLiteral("More ways"));
    QVERIFY(trailing->state().checkable);
    QVERIFY(!trailing->state().checked);
    QVERIFY(!trailing->state().selected);
    QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checked"), true));
    QVERIFY(trailing->state().checked);
    QVERIFY(trailing->state().selected);
    QCOMPARE(trailing->role(), QAccessible::Button);
    // the leading one is never checkable
    QVERIFY(!leading->state().checkable);
    QVERIFY(!leading->state().selected);
    QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checked"), false));
    QVERIFY(!trailing->state().checked);
    QVERIFY(!trailing->state().selected);
    // no longer checkable, it is a plain button
    QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checked"), true));
    QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checkable"), false));
    QVERIFY(!trailing->state().selected);
    QCOMPARE(trailing->role(), QAccessible::Button);
}

// A trailing button without trailingText has no name: the origin's has none either unless the
// app describes its icon. An app gives it one.
void tst_SplitButtonAccessible::noTrailingText()
{
    const std::unique_ptr<QQuickItem> button =
            create("SplitButton { text: \"Send\"; trailingIconName: \"keyboard_arrow_down\" }");
    QVERIFY(button);
    QAccessibleInterface *leading = interfaceOf(button.get(), "leadingItem");
    QAccessibleInterface *trailing = interfaceOf(button.get(), "trailingItem");
    QVERIFY(leading && trailing);
    QCOMPARE(leading->text(QAccessible::Name), QStringLiteral("Send"));
    QCOMPARE(trailing->role(), QAccessible::Button);
    QCOMPARE(trailing->text(QAccessible::Name), QString());
    QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("trailingText"),
                                QStringLiteral("More")));
    QCOMPARE(trailing->text(QAccessible::Name), QStringLiteral("More"));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_SplitButtonAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_accessible.moc"
