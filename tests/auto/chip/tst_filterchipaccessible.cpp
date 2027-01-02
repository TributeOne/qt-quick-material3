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
#include <QtCore/QScopeGuard>

#include <memory>

// The filter chip as assistive technology sees it. Qt Quick Controls gives a control its
// role and its name only while accessibility is in use, so this is a program of its own that
// switches it on before anything is loaded.
class tst_FilterChipAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void chip();
    void checkedState_data();
    void checkedState();
    void checkedToldOnce();
    void pressAction();
    void tooltip();
    void withoutText();
    void nameOfTheApp();
    void avatarIsNoElement();
    void deleteButton();
    void deleteButtonPressAction();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

void tst_FilterChipAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_FilterChipAccessible::create(const QByteArray &qml)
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

// The chip is a button with its label as name, selected while it is selected: the source's
// Semantics with button and selected around the chip (chip.dart:1484-1496), as the segments of
// a SegmentedButton. For checked see checkedState().
void tst_FilterChipAccessible::chip()
{
    const std::unique_ptr<QQuickItem> chip = create("FilterChip { text: \"Albums\" }");
    QVERIFY(chip);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(chip.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Albums"));
    QCOMPARE(interface->text(QAccessible::Description), QString());
    QVERIFY(!interface->state().selected);
    QVERIFY(!interface->state().disabled);
    QVERIFY(interface->state().focusable);
    // neither the line of the label nor the check mark is an element beside the chip
    QCOMPARE(interface->childCount(), 0);

    // the selection the app sets
    chip->setProperty("checked", true);
    QVERIFY(interface->state().selected);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->childCount(), 0);
    chip->setProperty("checked", false);
    QVERIFY(!interface->state().selected);

    // the name follows the label
    chip->setProperty("text", QStringLiteral("Songs"));
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Songs"));

    // a chip without onSelected (chip.dart:1494)
    chip->setEnabled(false);
    QVERIFY(interface->state().disabled);
    QCOMPARE(interface->role(), QAccessible::Button);
}

void tst_FilterChipAccessible::checkedState_data()
{
    QTest::addColumn<bool>("ios");
    QTest::addColumn<bool>("late");
    QTest::newRow("told as checked") << false << false;
    QTest::newRow("told as checked, listened to later") << false << true;
    QTest::newRow("told as selected") << true << false;
    QTest::newRow("told as selected, listened to later") << true << true;
}

// Whether the chip is selected reaches the user on every platform: Qt tells iOS of selected,
// and the others of checked, of a button that is checkable. Not both on iOS, which would say
// it twice. The template writes its own state when assistive technology is switched on, and
// with every toggle of the chip, which is checkable for Qt.
void tst_FilterChipAccessible::checkedState()
{
    QFETCH(bool, ios);
    QFETCH(bool, late);
    const auto active = qScopeGuard([] { QAccessible::setActive(true); });
    if (late)
        QAccessible::setActive(false);
    const std::unique_ptr<QQuickItem> chip = create("FilterChip { text: \"Albums\"; checked: true }");
    QVERIFY(chip);
    auto *rule = chip->findChild<QObject *>("tellsChecked");
    QVERIFY(rule);
    QCOMPARE(rule->property("checkable").toBool(), true); // the test does not run on iOS
    rule->setProperty("checkable", !ios);
    if (late)
        QAccessible::setActive(true);

    const auto check = [&](bool selected) {
        const QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(chip.get());
        QVERIFY(interface);
        QCOMPARE(interface->role(), QAccessible::Button);
        QCOMPARE(bool(interface->state().selected), selected);
        QCOMPARE(bool(interface->state().checkable), !ios);
        QCOMPARE(bool(interface->state().checked), !ios && selected);
    };
    check(true);
    if (QTest::currentTestFailed())
        return;
    // set by the app
    chip->setProperty("checked", false);
    check(false);
    if (QTest::currentTestFailed())
        return;
    // toggled by the user, where the template tells of its own checked
    QVERIFY(QMetaObject::invokeMethod(chip.get(), "toggle"));
    check(true);
    if (QTest::currentTestFailed())
        return;
    // the chip made a plain button and a checkable one again
    chip->setProperty("checkable", false);
    chip->setProperty("checkable", true);
    check(true);
}

// A toggle is told once, not also the old state again in between: the template writes the
// new checked before it tells of its own change (accessibility/TellsChecked.qml)
void tst_FilterChipAccessible::checkedToldOnce()
{
    const std::unique_ptr<QQuickItem> chip = create("FilterChip { text: \"Albums\" }");
    QVERIFY(chip);
    QObject *accessible = nullptr;
    for (QObject *child : chip->children()) {
        if (child->inherits("QQuickAccessibleAttached"))
            accessible = child;
    }
    QVERIFY(accessible);
    const QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(chip.get());
    QVERIFY(interface);
    QSignalSpy told(accessible, SIGNAL(checkedChanged(bool)));
    // toggled by the user
    QVERIFY(QMetaObject::invokeMethod(chip.get(), "toggle"));
    QCOMPARE(told.count(), 1);
    QVERIFY(interface->state().checked);
    QVERIFY(QMetaObject::invokeMethod(chip.get(), "toggle"));
    QCOMPARE(told.count(), 2);
    QVERIFY(!interface->state().checked);
    // set by the app
    chip->setProperty("checked", true);
    QCOMPARE(told.count(), 3);
    QVERIFY(interface->state().checked);
}

// The role of a button brings the press action, which toggles the chip as a tap does; the chip
// adds none of its own
void tst_FilterChipAccessible::pressAction()
{
    const std::unique_ptr<QQuickItem> chip = create("FilterChip { text: \"Albums\" }");
    QVERIFY(chip);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(chip.get());
    QVERIFY(interface);
    QAccessibleActionInterface *actions = interface->actionInterface();
    QVERIFY(actions);
    QCOMPARE(actions->actionNames().count(QAccessibleActionInterface::pressAction()), 1);
    QSignalSpy toggled(chip.get(), SIGNAL(toggled()));
    QSignalSpy clicked(chip.get(), SIGNAL(clicked()));
    actions->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(chip->property("checked").toBool(), true);
    QCOMPARE(toggled.count(), 1);
    QCOMPARE(clicked.count(), 1);
    QVERIFY(interface->state().selected);
    actions->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(chip->property("checked").toBool(), false);
    QCOMPARE(toggled.count(), 2);

    // not of a disabled chip
    chip->setEnabled(false);
    actions->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(chip->property("checked").toBool(), false);
    QCOMPARE(toggled.count(), 2);
}

// The tooltip is the chip's description beside its label (chip.dart:1421-1423), and only
// while the chip can be tapped
void tst_FilterChipAccessible::tooltip()
{
    const std::unique_ptr<QQuickItem> chip =
            create("FilterChip { text: \"Albums\"; tooltip: \"Show albums only\" }");
    QVERIFY(chip);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(chip.get());
    QVERIFY(interface);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Albums"));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Show albums only"));
    chip->setEnabled(false);
    QCOMPARE(interface->text(QAccessible::Description), QString());
    chip->setEnabled(true);
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Show albums only"));
}

// A chip without a label is named by its tooltip, which is then not its description as well,
// as an IconButton and a segment without a label (buttons/IconButton.qml): a tooltip is the
// label of an element that has no other on iOS (flutter 3.47.9: engine/src/flutter/shell/
// platform/darwin/ios/framework/Source/SemanticsObject.mm:528-530), and an element without
// a name, a value and a description is none there. The name stays while the chip is
// disabled and shows no tooltip.
void tst_FilterChipAccessible::withoutText()
{
    const std::unique_ptr<QQuickItem> chip = create(
            "FilterChip { tooltip: \"Albums only\"; avatar: Icon { name: \"album\" } }");
    QVERIFY(chip);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(chip.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Albums only"));
    QCOMPARE(interface->text(QAccessible::Description), QString());
    QCOMPARE(interface->childCount(), 0);

    chip->setEnabled(false);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Albums only"));
    QCOMPARE(interface->text(QAccessible::Description), QString());
    chip->setEnabled(true);

    // the name follows the tooltip
    chip->setProperty("tooltip", QStringLiteral("Songs only"));
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Songs only"));

    // with a label the tooltip is the description again
    chip->setProperty("text", QStringLiteral("Songs"));
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Songs"));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Songs only"));
    chip->setProperty("text", QString());
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Songs only"));
    QCOMPARE(interface->text(QAccessible::Description), QString());

    // with neither it has no name
    chip->setProperty("tooltip", QString());
    QCOMPARE(interface->text(QAccessible::Name), QString());
}

// A chip without a text whose name the app sets, a square with an icon alone
// (RawChip.qml): that name wins over the tooltip, which stays no description
void tst_FilterChipAccessible::nameOfTheApp()
{
    const std::unique_ptr<QQuickItem> chip =
            create("FilterChip { checked: true; checkable: false\n"
                   "avatar: Icon { name: \"close\" }\n"
                   "Accessible.name: \"Clear the filters\" }");
    QVERIFY(chip);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(chip.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Clear the filters"));
    QVERIFY(interface->state().selected);

    chip->setProperty("tooltip", QStringLiteral("Clear"));
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Clear the filters"));
    QCOMPARE(interface->text(QAccessible::Description), QString());
}

// An icon as the avatar means nothing by itself (icons/Icon.qml), and the scrim and the check
// mark over it neither
void tst_FilterChipAccessible::avatarIsNoElement()
{
    const std::unique_ptr<QQuickItem> chip = create(
            "FilterChip { text: \"Albums\"; checked: true; avatar: Icon { name: \"album\" } }");
    QVERIFY(chip);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(chip.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QVERIFY(interface->state().selected);
    QCOMPARE(interface->childCount(), 0);
}

// The delete icon of a chip that can be deleted is a button of its own inside the chip
// (chip.dart:2449-2453), named by its tooltip, "Delete" (chip.dart:1286-1290;
// material_localizations.dart:1086). The glyph of the icon is no element. Without a message
// it has no tooltip and is still named "Delete", and it keeps its name while the chip is
// disabled and it shows no tooltip (chip.dart:1290): an element without a name, a value and
// a description is none on iOS.
void tst_FilterChipAccessible::deleteButton()
{
    const std::unique_ptr<QQuickItem> chip =
            create("FilterChip { text: \"Albums\"; deletable: true }");
    QVERIFY(chip);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(chip.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Albums"));
    QCOMPARE(interface->childCount(), 1);

    QAccessibleInterface *button = interface->child(0);
    QVERIFY(button);
    QCOMPARE(button->object(), chip->property("deleteButtonItem").value<QObject *>());
    QCOMPARE(button->role(), QAccessible::Button);
    QCOMPARE(button->text(QAccessible::Name), QStringLiteral("Delete"));
    QCOMPARE(button->text(QAccessible::Description), QString());
    QVERIFY(!button->state().disabled);
    QVERIFY(button->state().focusable);
    QVERIFY(!button->state().checkable);
    QCOMPARE(button->childCount(), 0);
    QCOMPARE(button->parent(), interface);
    // inside the chip
    QVERIFY(interface->rect().contains(button->rect()));
    QVERIFY(button->rect().width() < interface->rect().width());

    // the name follows the message
    chip->setProperty("deleteButtonTooltipMessage", QStringLiteral("Remove the filter"));
    QCOMPARE(button->text(QAccessible::Name), QStringLiteral("Remove the filter"));

    // without a message it is "Delete"
    chip->setProperty("deleteButtonTooltipMessage", QString());
    QCOMPARE(button->text(QAccessible::Name), QStringLiteral("Delete"));
    QCOMPARE(button->text(QAccessible::Description), QString());
    chip->setProperty("deleteButtonTooltipMessage", QStringLiteral("Remove the filter"));

    // a selected chip: the chip is selected, not its delete button
    chip->setProperty("checked", true);
    QVERIFY(interface->state().selected);
    QVERIFY(!button->state().selected);
    QCOMPARE(interface->childCount(), 1);

    // a chip without onSelected cannot be deleted (chip.dart:1297)
    chip->setEnabled(false);
    QVERIFY(button->state().disabled);
    QCOMPARE(button->text(QAccessible::Name), QStringLiteral("Remove the filter"));
    QCOMPARE(button->text(QAccessible::Description), QString());
    chip->setEnabled(true);

    // without onDeleted there is no such button
    chip->setProperty("deletable", false);
    QCOMPARE(interface->childCount(), 0);
}

// Pressing the delete button deletes and does not toggle the chip; pressing the chip toggles
// it and does not delete
void tst_FilterChipAccessible::deleteButtonPressAction()
{
    const std::unique_ptr<QQuickItem> chip =
            create("FilterChip { text: \"Albums\"; deletable: true }");
    QVERIFY(chip);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(chip.get());
    QVERIFY(interface);
    QCOMPARE(interface->childCount(), 1);
    QAccessibleInterface *button = interface->child(0);
    QVERIFY(button);
    QAccessibleActionInterface *actions = button->actionInterface();
    QVERIFY(actions);
    QCOMPARE(actions->actionNames().count(QAccessibleActionInterface::pressAction()), 1);
    QSignalSpy deleted(chip.get(), SIGNAL(deleted()));
    QSignalSpy toggled(chip.get(), SIGNAL(toggled()));
    QSignalSpy clicked(chip.get(), SIGNAL(clicked()));
    actions->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(deleted.count(), 1);
    QCOMPARE(toggled.count(), 0);
    QCOMPARE(clicked.count(), 0);
    QCOMPARE(chip->property("checked").toBool(), false);

    QAccessibleActionInterface *chipActions = interface->actionInterface();
    QVERIFY(chipActions);
    chipActions->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(toggled.count(), 1);
    QCOMPARE(deleted.count(), 1);

    // not of a disabled chip
    chip->setEnabled(false);
    actions->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(deleted.count(), 1);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_FilterChipAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_filterchipaccessible.moc"
