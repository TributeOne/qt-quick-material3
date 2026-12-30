// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>

#include <memory>

// A DatePickerDialog as assistive technology sees it. A program of its own that switches
// accessibility on before anything is loaded, as tst_dialogaccessible.cpp.
//
// The source: the line above the date is heard once (date_picker.dart:1002-1007), here as the
// dialog's name, the date as a text, the button of the entry modes by its tooltip (:745-770), the
// field by its label with its error (input_decorator.dart:2756-2758), and the buttons by their
// texts.
class tst_DatePickerDialogAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void isHeard();
};

void tst_DatePickerDialogAccessible::initTestCase()
{
    QAccessible::setActive(true);
}

static void elementsBelow(QAccessibleInterface *parent, QList<QAccessibleInterface *> &found)
{
    for (int i = 0; i < parent->childCount(); ++i) {
        if (QAccessibleInterface *child = parent->child(i)) {
            found << child;
            elementsBelow(child, found);
        }
    }
}

// The elements of the given name in the dialog, whose own element is the item that holds the
// background
static QList<QAccessibleInterface *> named(const QObject *dialog, const QString &name)
{
    const auto *background = dialog->property("background").value<QQuickItem *>();
    QList<QAccessibleInterface *> found;
    elementsBelow(QAccessible::queryAccessibleInterface(background->parentItem()), found);
    found.removeIf([name](QAccessibleInterface *one) {
        return one->text(QAccessible::Name) != name;
    });
    return found;
}

void tst_DatePickerDialogAccessible::isHeard()
{
    QQuickView view;
    view.resize(400, 700);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    QQmlComponent component(view.engine());
    component.setData("import QtQuick\nimport Material3\n"
                      "Item { width: 400; height: 700\n"
                      "function wrong() { dialog.inputField.text = \"x\"; dialog.confirm() }\n"
                      "DatePickerDialog { id: dialog; objectName: \"dialog\"\n"
                      "helpText: \"Day of the trip\"; locale: Qt.locale(\"en_US\")\n"
                      "firstDate: new Date(2016, 0, 1); lastDate: new Date(2016, 11, 31)\n"
                      "initialDate: new Date(2016, 0, 15) } }",
                      QUrl());
    const std::unique_ptr<QQuickItem> root(qobject_cast<QQuickItem *>(component.create()));
    QVERIFY2(root, "the page does not load");
    root->setParentItem(view.contentItem());
    QObject *dialog = root->findChild<QObject *>(QStringLiteral("dialog"));
    QVERIFY(dialog);
    QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
    QTRY_VERIFY(dialog->property("opened").toBool());

    const auto *background = dialog->property("background").value<QQuickItem *>();
    QAccessibleInterface *whole = QAccessible::queryAccessibleInterface(background->parentItem());
    QVERIFY(whole);
    QCOMPARE(whole->role(), QAccessible::Dialog);
    QCOMPARE(whole->text(QAccessible::Name), QStringLiteral("Day of the trip"));
    // that line is no element beside it
    QCOMPARE(named(dialog, QStringLiteral("Day of the trip")).size(), 0);

    // the role, and that there is one of it
    const auto role = [dialog](const QString &name) {
        const QList<QAccessibleInterface *> all = named(dialog, name);
        return all.size() == 1 ? all.first()->role() : QAccessible::NoRole;
    };
    QCOMPARE(role(QStringLiteral("Fri, Jan 15")), QAccessible::StaticText);
    QCOMPARE(role(QStringLiteral("Cancel")), QAccessible::Button);
    QCOMPARE(role(QStringLiteral("OK")), QAccessible::Button);
    QCOMPARE(role(QStringLiteral("Switch to input")), QAccessible::Button);
    QCOMPARE(named(dialog, QStringLiteral("Switch to calendar")).size(), 0);

    QVERIFY(QMetaObject::invokeMethod(dialog, "toggleEntryMode"));
    QCOMPARE(role(QStringLiteral("Switch to calendar")), QAccessible::Button);
    QCOMPARE(named(dialog, QStringLiteral("Switch to input")).size(), 0);
    auto *field = dialog->property("inputField").value<QQuickItem *>();
    QVERIFY(field);
    QAccessibleInterface *input = QAccessible::queryAccessibleInterface(field);
    QVERIFY(input);
    QCOMPARE(input->role(), QAccessible::EditableText);
    QVERIFY2(input->text(QAccessible::Name).startsWith(QStringLiteral("Enter Date")),
             qPrintable(input->text(QAccessible::Name)));
    QCOMPARE(input->text(QAccessible::Description), QString());
    QVERIFY(QMetaObject::invokeMethod(root.get(), "wrong"));
    QCOMPARE(input->text(QAccessible::Description), QStringLiteral("Invalid format."));
}

QTEST_MAIN(tst_DatePickerDialogAccessible)
#include "tst_datepickerdialogaccessible.moc"
