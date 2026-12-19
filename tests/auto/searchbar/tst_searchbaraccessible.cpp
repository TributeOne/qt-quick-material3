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

// The search bar as assistive technology sees it: one element, the editable text of a search
// (the source wraps its TextField in Semantics(inputType: SemanticsInputType.search) and keeps
// the InkWell out of the semantics, search_anchor.dart:1906-1912, :1930-1931), named by the
// hint while the hint shows (input_decorator.dart:2386-2398); a button in a slot is an element
// of its own. Qt Quick gives an item its role and its state only while accessibility is in use,
// so this is a program of its own that switches it on before anything is loaded.
class tst_SearchBarAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void bar();
    void ownName();
    void slotButton();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);
    static QAccessibleInterface *findChild(QAccessibleInterface *parent, QAccessible::Role role);

    QQuickView m_view;
};

void tst_SearchBarAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_SearchBarAccessible::create(const QByteArray &qml)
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

// The first shown element below parent, at any depth, that has the role
QAccessibleInterface *tst_SearchBarAccessible::findChild(QAccessibleInterface *parent,
                                                         QAccessible::Role role)
{
    for (int i = 0; i < parent->childCount(); ++i) {
        QAccessibleInterface *child = parent->child(i);
        if (!child || child->state().invisible)
            continue;
        if (child->role() == role)
            return child;
        if (QAccessibleInterface *found = findChild(child, role))
            return found;
    }
    return nullptr;
}

void tst_SearchBarAccessible::bar()
{
    const std::unique_ptr<QQuickItem> bar = create(
            "SearchBar { width: 360; placeholderText: \"Search\"\n"
            "leading: Icon { name: \"search\" } }");
    QVERIFY(bar);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(bar.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::EditableText);
    QVERIFY(interface->state().searchEdit);
    QVERIFY(interface->state().editable);
    QVERIFY(interface->state().focusable);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Search"));
    // the hint and the leading icon are no elements of their own
    QCOMPARE(findChild(interface, QAccessible::StaticText), nullptr);

    // the hint goes with the first letter, and with it the name
    QVERIFY(QQmlProperty::write(bar.get(), QStringLiteral("text"), QStringLiteral("abc")));
    QCOMPARE(interface->text(QAccessible::Name), QString());
    QCOMPARE(interface->text(QAccessible::Value), QStringLiteral("abc"));
}

void tst_SearchBarAccessible::ownName()
{
    const std::unique_ptr<QQuickItem> bar = create(
            "SearchBar { width: 360; placeholderText: \"Search\"; Accessible.name: \"Songs\" }");
    QVERIFY(bar);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(bar.get());
    QVERIFY(interface);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Songs"));
    QVERIFY(interface->state().searchEdit);
}

void tst_SearchBarAccessible::slotButton()
{
    const std::unique_ptr<QQuickItem> bar = create(
            "SearchBar { width: 360; placeholderText: \"Search\"\n"
            "trailing: [IconButton { icon.name: \"more_vert\"; text: \"More\" }] }");
    QVERIFY(bar);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(bar.get());
    QVERIFY(interface);
    QAccessibleInterface *button = findChild(interface, QAccessible::Button);
    QVERIFY(button);
    QCOMPARE(button->text(QAccessible::Name), QStringLiteral("More"));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_SearchBarAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_searchbaraccessible.moc"
