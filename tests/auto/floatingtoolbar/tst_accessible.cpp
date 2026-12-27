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

// A HorizontalFloatingToolbar and a VerticalFloatingToolbar as assistive technology sees
// them: the toolbar itself is no element, as the origin's is a row or a column without a role
// (compose material3: FloatingToolbar.kt:1498-1559, 1722-1783); its buttons are, each with its
// name; and what a collapsed toolbar does not show is not seen, as the origin composes it no
// longer (compose animation 1.12.0: AnimatedVisibility.kt:780, 854). Qt Quick Controls gives a
// control its role and its name only while accessibility is in use, so this is a program of
// its own that switches it on before anything is loaded.
class tst_FloatingToolbarAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void buttons_data();
    void buttons();
    void collapsed_data();
    void collapsed();
    void toolbarIsNoElement();
    void withAButton_data();
    void withAButton();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

void tst_FloatingToolbarAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(500, 500);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_FloatingToolbarAccessible::create(const QByteArray &qml)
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

static QByteArray source(const QByteArray &type, bool expanded)
{
    return type + " {\nexpanded: " + (expanded ? "true" : "false")
            + "\nleadingContent: [ IconButton { icon.name: \"arrow_back\"; text: \"Back\" } ]\n"
              "trailingContent: [ IconButton { icon.name: \"more_vert\"; text: \"More\" } ]\n"
              "IconButton { icon.name: \"edit\"; text: \"Edit\" }\n"
              "IconButton { icon.name: \"share\"; text: \"Share\" }\n}";
}

// The element with a name below an element, whether it says that it is seen or not
static QAccessibleInterface *named(QAccessibleInterface *interface, const QString &name)
{
    if (!interface)
        return nullptr;
    if (interface->text(QAccessible::Name) == name)
        return interface;
    for (int i = 0; i < interface->childCount(); ++i) {
        if (QAccessibleInterface *found = named(interface->child(i), name))
            return found;
    }
    return nullptr;
}

static void types()
{
    QTest::addColumn<QByteArray>("type");
    QTest::newRow("horizontal") << QByteArray("HorizontalFloatingToolbar");
    QTest::newRow("vertical") << QByteArray("VerticalFloatingToolbar");
}

void tst_FloatingToolbarAccessible::buttons_data()
{
    types();
}

void tst_FloatingToolbarAccessible::buttons()
{
    QFETCH(QByteArray, type);
    const std::unique_ptr<QQuickItem> bar = create(source(type, true));
    QVERIFY(bar);
    QAccessibleInterface *window = QAccessible::queryAccessibleInterface(&m_view);
    QVERIFY(window);
    for (const QString &name : { QStringLiteral("Back"), QStringLiteral("Edit"),
                                 QStringLiteral("Share"), QStringLiteral("More") }) {
        QAccessibleInterface *button = named(window, name);
        QVERIFY2(button, qPrintable(name));
        QCOMPARE(button->role(), QAccessible::Button);
        QVERIFY(!button->state().invisible);
        QVERIFY(button->state().focusable);
    }
}

void tst_FloatingToolbarAccessible::collapsed_data()
{
    types();
}

void tst_FloatingToolbarAccessible::collapsed()
{
    QFETCH(QByteArray, type);
    const std::unique_ptr<QQuickItem> bar = create(source(type, false));
    QVERIFY(bar);
    QAccessibleInterface *window = QAccessible::queryAccessibleInterface(&m_view);
    QVERIFY(window);
    // Qt lists what is not visible too, and says of it that it is not seen: that is what
    // "not there" is for assistive technology, which the platforms then leave out
    for (const QString &name : { QStringLiteral("Back"), QStringLiteral("More") }) {
        QAccessibleInterface *button = named(window, name);
        QVERIFY2(button, qPrintable(name));
        QVERIFY(button->state().invisible);
    }
    for (const QString &name : { QStringLiteral("Edit"), QStringLiteral("Share") }) {
        QAccessibleInterface *button = named(window, name);
        QVERIFY2(button, qPrintable(name));
        QVERIFY(!button->state().invisible);
    }
    // expanded, all are seen
    QVERIFY(QQmlProperty::write(bar.get(), QStringLiteral("expanded"), true));
    QTRY_VERIFY(!bar->property("moving").toBool());
    for (const QString &name : { QStringLiteral("Back"), QStringLiteral("More") }) {
        QAccessibleInterface *button = named(window, name);
        QVERIFY(button && !button->state().invisible);
    }
}

void tst_FloatingToolbarAccessible::toolbarIsNoElement()
{
    const std::unique_ptr<QQuickItem> bar = create(source("HorizontalFloatingToolbar", true));
    QVERIFY(bar);
    // Nothing between the window and a button has a role or a name of its own: the toolbar,
    // its boxes and its rows are no elements
    QAccessibleInterface *window = QAccessible::queryAccessibleInterface(&m_view);
    QAccessibleInterface *edit = named(window, QStringLiteral("Edit"));
    QVERIFY(edit);
    int between = 0;
    for (QAccessibleInterface *at = edit->parent(); at && at != window; at = at->parent()) {
        ++between;
        QVERIFY2(at->role() == QAccessible::NoRole || at->role() == QAccessible::Client,
                 qPrintable(QString::number(int(at->role()))));
        QVERIFY(at->text(QAccessible::Name).isEmpty());
    }
    // and the toolbar's own item tells nothing either
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(bar.get());
    if (interface) {
        QVERIFY(interface->role() == QAccessible::NoRole
                || interface->role() == QAccessible::Client);
        QVERIFY(interface->text(QAccessible::Name).isEmpty());
        QVERIFY(!interface->state().focusable);
    }
    Q_UNUSED(between)
}

void tst_FloatingToolbarAccessible::withAButton_data()
{
    types();
}

// The floating action button beside a toolbar is a button named by its text; the content of
// a collapsed toolbar, which has no room then, is not seen
void tst_FloatingToolbarAccessible::withAButton()
{
    QFETCH(QByteArray, type);
    const std::unique_ptr<QQuickItem> bar =
            create(type + " {\nfloatingActionButton: FloatingToolbarFloatingActionButton {"
                          " icon.name: \"add\"; text: \"Add\" }\n"
                          "IconButton { icon.name: \"edit\"; text: \"Edit\" }\n}");
    QVERIFY(bar);
    QAccessibleInterface *window = QAccessible::queryAccessibleInterface(&m_view);
    QVERIFY(window);
    QAccessibleInterface *fab = named(window, QStringLiteral("Add"));
    QVERIFY(fab);
    QCOMPARE(fab->role(), QAccessible::Button);
    QVERIFY(!fab->state().invisible);
    QVERIFY(fab->state().focusable);
    QCOMPARE(fab->childCount(), 0);
    QAccessibleInterface *edit = named(window, QStringLiteral("Edit"));
    QVERIFY(edit && !edit->state().invisible);
    QVERIFY(QQmlProperty::write(bar.get(), QStringLiteral("expanded"), false));
    QTRY_VERIFY(!bar->property("moving").toBool());
    edit = named(window, QStringLiteral("Edit"));
    QVERIFY(edit && edit->state().invisible);
    fab = named(window, QStringLiteral("Add"));
    QVERIFY(fab && !fab->state().invisible);
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_FloatingToolbarAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_accessible.moc"
