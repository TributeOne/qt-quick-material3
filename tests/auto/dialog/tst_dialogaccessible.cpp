// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>

#include <memory>

// The dialog as assistive technology sees it. Qt Quick Controls gives an element its role
// and its name only while accessibility is in use, so this is a program of its own that
// switches it on before anything is loaded.
//
// The source: the dialog has a role of its own (dialog.dart:93, 317, 958) and is named by
// its title (dialog.dart:850-856), whose line is no element beside it; the content is
// read as what it is (dialog.dart:881).
class tst_DialogAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void roleAndName_data();
    void roleAndName();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);
    QAccessibleInterface *dialogInterface(QObject *dialog);

    QQuickView m_view;
};

void tst_DialogAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(360, 320);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_DialogAccessible::create(const QByteArray &qml)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport QtQuick.Controls\nimport Material3\n"
                      "Item { width: 360; height: 320\n"
                      + qml + "\n}",
                      QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    return item;
}

// The element of an open popup is the item that holds its background
QAccessibleInterface *tst_DialogAccessible::dialogInterface(QObject *dialog)
{
    QQuickItem *background = dialog->property("background").value<QQuickItem *>();
    if (!background || !background->parentItem())
        return nullptr;
    return QAccessible::queryAccessibleInterface(background->parentItem());
}

static QStringList namesBelow(QAccessibleInterface *interface)
{
    QStringList names;
    for (int i = 0; i < interface->childCount(); ++i) {
        QAccessibleInterface *child = interface->child(i);
        if (!child)
            continue;
        names << child->text(QAccessible::Name);
        names << namesBelow(child);
    }
    return names;
}

void tst_DialogAccessible::roleAndName_data()
{
    QTest::addColumn<QByteArray>("qml");
    QTest::addColumn<QString>("content");

    QTest::newRow("Dialog") << QByteArray("Dialog { id: dialog; objectName: \"dialog\"\n"
                                          "title: \"Delete the file?\"\n"
                                          "standardButtons: Dialog.Cancel | Dialog.Ok\n"
                                          "Label { text: \"It cannot be restored.\" } }")
                            << QStringLiteral("It cannot be restored.");
    QTest::newRow("AlertDialog") << QByteArray("AlertDialog { id: dialog; objectName: \"dialog\"\n"
                                               "icon: \"delete_outline\"\n"
                                               "title: \"Delete the file?\"\n"
                                               "content: \"It cannot be restored.\"\n"
                                               "standardButtons: Dialog.Cancel | Dialog.Ok }")
                                 << QStringLiteral("It cannot be restored.");
    // an app's own footer is read last as well
    QTest::newRow("app footer") << QByteArray("Dialog { id: dialog; objectName: \"dialog\"\n"
                                              "title: \"Delete the file?\"\n"
                                              "Label { text: \"It cannot be restored.\" }\n"
                                              "footer: Row { Button { text: \"Cancel\" }\n"
                                              "Button { text: \"OK\" } } }")
                                << QStringLiteral("It cannot be restored.");
}

void tst_DialogAccessible::roleAndName()
{
    QFETCH(QByteArray, qml);
    QFETCH(QString, content);

    const std::unique_ptr<QQuickItem> root = create(qml);
    QVERIFY(root);
    QObject *dialog = root->findChild<QObject *>(QStringLiteral("dialog"));
    QVERIFY(dialog);
    QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
    QTRY_VERIFY(dialog->property("opened").toBool());

    QAccessibleInterface *interface = dialogInterface(dialog);
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Dialog);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Delete the file?"));
    // the content is read as an element of its own; Qt gives a style no way to make it
    // the description of the dialog's element, which is the popup's own item
    const QStringList names = namesBelow(interface);
    // the line of the title is no element of its own; the buttons are
    qInfo().noquote() << "elements:" << names.join(QStringLiteral(" | "));
    QVERIFY2(!names.contains(QStringLiteral("Delete the file?")), qPrintable(names.join(',')));
    QVERIFY(names.contains(QStringLiteral("OK")));
    QVERIFY(names.contains(QStringLiteral("Cancel")));
    // read in the source's order (dialog.dart:922-927): the content, then the buttons as
    // they stand, Cancel before OK; the content's element is its text
    QVERIFY(names.contains(content));
    QVERIFY2(names.indexOf(content) < names.indexOf(QStringLiteral("Cancel")),
             qPrintable(names.join(',')));
    QVERIFY2(names.indexOf(QStringLiteral("Cancel")) < names.indexOf(QStringLiteral("OK")),
             qPrintable(names.join(',')));
    QCOMPARE(names.count(QStringLiteral("Delete the file?")), 0);
}

QTEST_MAIN(tst_DialogAccessible)
#include "tst_dialogaccessible.moc"
