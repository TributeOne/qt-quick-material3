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
#include <QtCore/QScopeGuard>

#include <memory>

// The segmented button as assistive technology sees it. Qt Quick Controls gives a control
// its role and its name only while accessibility is in use, so this is a program of its
// own that switches it on before anything is loaded.
class tst_SegmentedButtonAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void segments();
    void checkedState_data();
    void checkedState();
    void buttonName();
    void iconOnlyName();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);
    static QQuickItem *segmentAt(QQuickItem *button, int index);

    QQuickView m_view;
};

void tst_SegmentedButtonAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_SegmentedButtonAccessible::create(const QByteArray &qml)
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

QQuickItem *tst_SegmentedButtonAccessible::segmentAt(QQuickItem *button, int index)
{
    QQuickItem *segment = nullptr;
    QMetaObject::invokeMethod(button, "itemAt", Q_RETURN_ARG(QQuickItem *, segment),
                              Q_ARG(int, index));
    return segment;
}

// Each segment is a button with its label as name, selected while it is selected: the source
// wraps each segment's TextButton in Semantics with selected (segmented_button.dart:651-657),
// as the toggle of buttons/IconButton.qml does. For checked see checkedState().
void tst_SegmentedButtonAccessible::segments()
{
    const std::unique_ptr<QQuickItem> button = create(
            "SegmentedButton {\n"
            "    selected: [1]\n"
            "    ButtonSegment { label: \"Day\" }\n"
            "    ButtonSegment { label: \"Week\" }\n"
            "    ButtonSegment { label: \"Month\"; enabled: false }\n"
            "}");
    QVERIFY(button);
    const QStringList names { QStringLiteral("Day"), QStringLiteral("Week"),
                              QStringLiteral("Month") };
    for (int i = 0; i < 3; ++i) {
        QQuickItem *segment = segmentAt(button.get(), i);
        QVERIFY2(segment, qPrintable(names.at(i)));
        QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(segment);
        QVERIFY(interface);
        QCOMPARE(interface->role(), QAccessible::Button);
        QCOMPARE(interface->text(QAccessible::Name), names.at(i));
        QCOMPARE(bool(interface->state().selected), i == 1);
        QCOMPARE(bool(interface->state().disabled), i == 2);
        QCOMPARE(bool(interface->state().focusable), i != 2);
        // neither the line of the label nor the check is an element beside the segment
        QCOMPARE(interface->childCount(), 0);
    }

    // the selection the app sets
    QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("selected"),
                                QVariant::fromValue(QList<int> { 0 })));
    QVERIFY(QAccessible::queryAccessibleInterface(segmentAt(button.get(), 0))->state().selected);
    QVERIFY(!QAccessible::queryAccessibleInterface(segmentAt(button.get(), 1))->state().selected);

    // the whole button disabled
    button->setEnabled(false);
    for (int i = 0; i < 3; ++i) {
        QAccessibleInterface *interface =
                QAccessible::queryAccessibleInterface(segmentAt(button.get(), i));
        QVERIFY(interface->state().disabled);
        QCOMPARE(interface->role(), QAccessible::Button);
    }
}

void tst_SegmentedButtonAccessible::checkedState_data()
{
    QTest::addColumn<bool>("ios");
    QTest::addColumn<bool>("late");
    QTest::newRow("told as checked") << false << false;
    QTest::newRow("told as checked, listened to later") << false << true;
    QTest::newRow("told as selected") << true << false;
    QTest::newRow("told as selected, listened to later") << true << true;
}

// Which segment is selected reaches the user on every platform: Qt tells iOS of selected, and
// the others of checked, of a button that is checkable. Not both on iOS, which would say it
// twice. The template writes its own state when assistive technology is switched on.
void tst_SegmentedButtonAccessible::checkedState()
{
    QFETCH(bool, ios);
    QFETCH(bool, late);
    const auto active = qScopeGuard([] { QAccessible::setActive(true); });
    if (late)
        QAccessible::setActive(false);
    const std::unique_ptr<QQuickItem> button = create(
            "SegmentedButton { selected: [1]\n"
            "ButtonSegment { label: \"Day\" } ButtonSegment { label: \"Week\" } }");
    QVERIFY(button);
    for (int i = 0; i < 2; ++i) {
        auto *rule = segmentAt(button.get(), i)->findChild<QObject *>("tellsChecked");
        QVERIFY(rule);
        QCOMPARE(rule->property("checkable").toBool(), true); // the test does not run on iOS
        rule->setProperty("checkable", !ios);
    }
    if (late)
        QAccessible::setActive(true);

    const auto check = [&](int selected) {
        for (int i = 0; i < 2; ++i) {
            const QAccessibleInterface *interface =
                    QAccessible::queryAccessibleInterface(segmentAt(button.get(), i));
            QVERIFY(interface);
            QCOMPARE(interface->role(), QAccessible::Button);
            QCOMPARE(bool(interface->state().selected), i == selected);
            QCOMPARE(bool(interface->state().checkable), !ios);
            QCOMPARE(bool(interface->state().checked), !ios && i == selected);
        }
    };
    check(1);
    if (QTest::currentTestFailed())
        return;
    QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("selected"),
                                QVariant::fromValue(QList<int> { 0 })));
    check(0);
}

void tst_SegmentedButtonAccessible::buttonName()
{
    const std::unique_ptr<QQuickItem> button = create(
            "SegmentedButton { selected: [0]\n"
            "ButtonSegment { label: \"Day\"; buttonObjectName: \"day\" }\n"
            "ButtonSegment { label: \"Week\" } }");
    QVERIFY(button);
    QCOMPARE(segmentAt(button.get(), 0)->objectName(), QStringLiteral("day"));
    QCOMPARE(segmentAt(button.get(), 1)->objectName(), QString());
}

// A segment without a label is named by its tooltip, which is then not its description as
// well. The source has nothing else for it: the segment is its TextButton with the icon as
// child and the Tooltip around it (segmented_button.dart:580, 647-657), and a tooltip is
// the label of an element that has no other on iOS (flutter 3.47.9: engine/src/flutter/
// shell/platform/darwin/ios/framework/Source/SemanticsObject.mm:528-530), as with an
// IconButton (buttons/IconButton.qml). A segment with a label keeps it as name and its
// tooltip as description; one with neither has no name.
void tst_SegmentedButtonAccessible::iconOnlyName()
{
    const std::unique_ptr<QQuickItem> button = create(
            "SegmentedButton {\n"
            "    selected: [1]\n"
            "    ButtonSegment { iconName: \"today\"; tooltip: \"Day\" }\n"
            "    ButtonSegment { iconName: \"date_range\"; tooltip: \"Week\" }\n"
            "    ButtonSegment { iconName: \"calendar_month\" }\n"
            "    ButtonSegment { label: \"Year\"; tooltip: \"The whole year\" }\n"
            "}");
    QVERIFY(button);
    const QStringList names { QStringLiteral("Day"), QStringLiteral("Week"), QString(),
                              QStringLiteral("Year") };
    const QStringList descriptions { QString(), QString(), QString(),
                                     QStringLiteral("The whole year") };
    for (int i = 0; i < 4; ++i) {
        QQuickItem *segment = segmentAt(button.get(), i);
        QVERIFY(segment);
        QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(segment);
        QVERIFY(interface);
        QCOMPARE(interface->role(), QAccessible::Button);
        QCOMPARE(interface->text(QAccessible::Name), names.at(i));
        QCOMPARE(interface->text(QAccessible::Description), descriptions.at(i));
        QCOMPARE(bool(interface->state().selected), i == 1);
        // neither the icon nor the check beside it is an element of its own
        QCOMPARE(interface->childCount(), 0);
    }

    // the name follows the tooltip
    QObject *first = segmentAt(button.get(), 0)->property("segment").value<QObject *>();
    QVERIFY(first);
    first->setProperty("tooltip", QStringLiteral("Today"));
    QCOMPARE(QAccessible::queryAccessibleInterface(segmentAt(button.get(), 0))
                     ->text(QAccessible::Name),
             QStringLiteral("Today"));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_SegmentedButtonAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_accessible.moc"
