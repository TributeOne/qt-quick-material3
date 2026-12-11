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

// TextField as assistive technology sees it: one element with the role of an editable
// text, the label as its name, the error text, else the helper text, else the hint as its
// description, and a new error text announced politely, as the source's error text is a
// live region (input_decorator.dart:420-422). Qt Quick gives an item its role and the
// implicit values only while accessibility is in use, so this is a program of its own
// that switches it on before anything is loaded.
class tst_TextFieldAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();
    void init();
    void roleNameAndDescription();
    void appValuesWin();
    void errorIsAnnounced();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

// The announcements made since the last init(), as message and politeness
struct Announcement
{
    QString message;
    QAccessible::AnnouncementPoliteness politeness;
};
static QList<Announcement> s_announcements;
static QAccessible::UpdateHandler s_previousHandler = nullptr;

static void recordUpdate(QAccessibleEvent *event)
{
    if (event->type() == QAccessible::Announcement) {
        const auto *announcement = static_cast<QAccessibleAnnouncementEvent *>(event);
        s_announcements.append({ announcement->message(), announcement->politeness() });
    }
    if (s_previousHandler)
        s_previousHandler(event);
}

void tst_TextFieldAccessible::initTestCase()
{
    QAccessible::setActive(true);
    s_previousHandler = QAccessible::installUpdateHandler(recordUpdate);
    m_view.resize(320, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

void tst_TextFieldAccessible::cleanupTestCase()
{
    QAccessible::installUpdateHandler(s_previousHandler);
}

void tst_TextFieldAccessible::init()
{
    s_announcements.clear();
}

std::unique_ptr<QQuickItem> tst_TextFieldAccessible::create(const QByteArray &qml)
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

void tst_TextFieldAccessible::roleNameAndDescription()
{
    const std::unique_ptr<QQuickItem> field = create(
            "TextField { width: 280; labelText: \"Name\"; placeholderText: \"Jane\"\n"
            "prefixIcon: \"menu\"; suffixIcon: \"close\" }");
    QVERIFY(field);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(field.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::EditableText);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Name"));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Jane"));
    // the label, the hint, the icons and the supporting text are not elements of their own
    QCOMPARE(interface->childCount(), 0);

    QVERIFY(QQmlProperty::write(field.get(), QStringLiteral("helperText"),
                                QStringLiteral("As others see it")));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("As others see it"));
    QVERIFY(QQmlProperty::write(field.get(), QStringLiteral("errorText"),
                                QStringLiteral("Too short")));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Too short"));
    QCOMPARE(interface->childCount(), 0);
    QVERIFY(QQmlProperty::write(field.get(), QStringLiteral("errorText"), QString()));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("As others see it"));

    // without a label the name stays empty
    const std::unique_ptr<QQuickItem> bare = create("TextField { placeholderText: \"Search\" }");
    QVERIFY(bare);
    QAccessibleInterface *bareInterface = QAccessible::queryAccessibleInterface(bare.get());
    QVERIFY(bareInterface);
    QCOMPARE(bareInterface->text(QAccessible::Name), QString());
    QCOMPARE(bareInterface->text(QAccessible::Description), QStringLiteral("Search"));
}

void tst_TextFieldAccessible::appValuesWin()
{
    const std::unique_ptr<QQuickItem> field = create(
            "TextField { labelText: \"Label\"; helperText: \"Helper\"; errorText: \"Error\"\n"
            "Accessible.name: \"Own name\"; Accessible.description: \"Own description\" }");
    QVERIFY(field);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(field.get());
    QVERIFY(interface);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Own name"));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Own description"));
}

void tst_TextFieldAccessible::errorIsAnnounced()
{
    const std::unique_ptr<QQuickItem> field = create("TextField { labelText: \"Label\" }");
    QVERIFY(field);
    QVERIFY(s_announcements.isEmpty());
    QVERIFY(QQmlProperty::write(field.get(), QStringLiteral("errorText"),
                                QStringLiteral("Too short")));
    QCOMPARE(s_announcements.size(), 1);
    QCOMPARE(s_announcements.at(0).message, QStringLiteral("Too short"));
    QCOMPARE(s_announcements.at(0).politeness, QAccessible::AnnouncementPoliteness::Polite);
    // the same text again is no news, another one is
    QVERIFY(QQmlProperty::write(field.get(), QStringLiteral("errorText"),
                                QStringLiteral("Too short")));
    QCOMPARE(s_announcements.size(), 1);
    QVERIFY(QQmlProperty::write(field.get(), QStringLiteral("errorText"),
                                QStringLiteral("Taken")));
    QCOMPARE(s_announcements.size(), 2);
    QCOMPARE(s_announcements.at(1).message, QStringLiteral("Taken"));
    // the error going away is not announced
    QVERIFY(QQmlProperty::write(field.get(), QStringLiteral("errorText"), QString()));
    QCOMPARE(s_announcements.size(), 2);

    // a field made with an error does not announce it
    s_announcements.clear();
    const std::unique_ptr<QQuickItem> made = create("TextField { errorText: \"Wrong\" }");
    QVERIFY(made);
    QVERIFY(s_announcements.isEmpty());
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_TextFieldAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_textfieldaccessible.moc"
