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

#include <memory>

// Chip, ActionChip, ChoiceChip and InputChip as assistive technology sees them; FilterChip is in
// tst_filterchipaccessible.cpp, and what the platforms hear of a selection too, by the one rule
// of accessibility/TellsChecked.qml. The program switches accessibility on before anything is
// loaded, as there.
class tst_ChipsAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void actionChip();
    void selectableChips_data();
    void selectableChips();
    void inputChipThatOnlyTakesATap();
    void chip();
    void chipThatCanBeDeleted();
    void inputChipWithoutATap();
    void disabledInputChipHasItsTooltip();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

static QAccessibleInterface *interfaceOf(QObject *object)
{
    return QAccessible::queryAccessibleInterface(object);
}

// Whether the element offers to be pressed
static bool hasPress(QAccessibleInterface *interface)
{
    QAccessibleActionInterface *actions = interface->actionInterface();
    return actions && actions->actionNames().contains(QAccessibleActionInterface::pressAction());
}

void tst_ChipsAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_ChipsAccessible::create(const QByteArray &qml)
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

// A plain button (chip.dart:1484-1496). The source says that it is not selected; here a chip
// that cannot be selected says nothing of it.
void tst_ChipsAccessible::actionChip()
{
    const std::unique_ptr<QQuickItem> chip = create("ActionChip { text: \"Share\"\n"
                                                    "tooltip: \"Share the album\"\n"
                                                    "avatar: Icon { name: \"album\" } }");
    QVERIFY(chip);
    QAccessibleInterface *interface = interfaceOf(chip.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Share"));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Share the album"));
    QVERIFY(!interface->state().checkable);
    QVERIFY(!interface->state().selected);
    QVERIFY(interface->state().focusable);
    QCOMPARE(interface->childCount(), 0);
    QSignalSpy clicked(chip.get(), SIGNAL(clicked()));
    QVERIFY(hasPress(interface));
    interface->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(clicked.count(), 1);
    chip->setEnabled(false);
    QVERIFY(interface->state().disabled);
    QCOMPARE(interface->text(QAccessible::Description), QString());
}

void tst_ChipsAccessible::selectableChips_data()
{
    QTest::addColumn<QByteArray>("qml");
    QTest::newRow("ChoiceChip") << QByteArray("ChoiceChip { text: \"Albums\" }");
    QTest::newRow("InputChip") << QByteArray("InputChip { text: \"Albums\"; checkable: true }");
}

// A button that is selected or not, by the rule of FilterChip
void tst_ChipsAccessible::selectableChips()
{
    QFETCH(QByteArray, qml);
    const std::unique_ptr<QQuickItem> chip = create(qml);
    QVERIFY(chip);
    QAccessibleInterface *interface = interfaceOf(chip.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QVERIFY(interface->state().checkable); // the test does not run on iOS
    QVERIFY(!interface->state().checked);
    interface->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(chip->property("checked").toBool(), true);
    QVERIFY(interface->state().checked);
    QVERIFY(interface->state().selected);
    QCOMPARE(interface->childCount(), 0);
}

// The source's InputChip with onPressed: a tap selects nothing, so it is a plain button, until an
// app selects it
void tst_ChipsAccessible::inputChipThatOnlyTakesATap()
{
    const std::unique_ptr<QQuickItem> chip = create("InputChip { text: \"Jazz\" }");
    QVERIFY(chip);
    QAccessibleInterface *interface = interfaceOf(chip.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QVERIFY(!interface->state().checkable);
    QVERIFY(!interface->state().selected);
    QVERIFY(!interface->state().readOnly);
    QVERIFY(hasPress(interface));
    chip->setProperty("checked", true);
    QVERIFY(interface->state().checkable); // the test does not run on iOS
    QVERIFY(interface->state().checked);
    QVERIFY(interface->state().selected);
    chip->setProperty("checked", false);
    QVERIFY(!interface->state().checkable);
    QVERIFY(!interface->state().checked);
    chip->setProperty("checkable", true);
    QVERIFY(interface->state().checkable);
    QVERIFY(!interface->state().checked);
}

// A chip that does nothing is no button (button: tapEnabled, chip.dart:1485): a text, its
// label, that offers no press
void tst_ChipsAccessible::chip()
{
    const std::unique_ptr<QQuickItem> chip = create("Chip { text: \"Jazz\" }");
    QVERIFY(chip);
    QAccessibleInterface *interface = interfaceOf(chip.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::StaticText);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Jazz"));
    QVERIFY(!interface->state().disabled);
    QVERIFY(!interface->state().checkable);
    // The source's is not focusable (ink_well.dart:1397-1400, 1456). The element's own state is
    // focusable for every text, whatever the item says (Qt 6.11.3:
    // QAccessibleQuickItem::state()): a known deviation (PassiveChip.qml), so the item is asked
    QVERIFY(!chip->activeFocusOnTab());
    QVERIFY(!hasPress(interface));
    QCOMPARE(interface->childCount(), 0);
}

// The delete button in it is a button of its own (chip.dart:2449-2453)
void tst_ChipsAccessible::chipThatCanBeDeleted()
{
    const std::unique_ptr<QQuickItem> chip = create("Chip { text: \"Jazz\"; deletable: true }");
    QVERIFY(chip);
    QAccessibleInterface *interface = interfaceOf(chip.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::StaticText);
    QCOMPARE(interface->childCount(), 1);
    QAccessibleInterface *button = interface->child(0);
    QVERIFY(button);
    QCOMPARE(button->role(), QAccessible::Button);
    QCOMPARE(button->text(QAccessible::Name), QStringLiteral("Delete"));
    QVERIFY(button->state().focusable);
    QSignalSpy deleted(chip.get(), SIGNAL(deleted()));
    QVERIFY(hasPress(button));
    button->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(deleted.count(), 1);
}

// An InputChip with neither onPressed nor onSelected: a text, and a button again when it takes
// a tap again
void tst_ChipsAccessible::inputChipWithoutATap()
{
    const std::unique_ptr<QQuickItem> chip = create(
            "InputChip { text: \"Jazz\"; interactive: false; checked: true; deletable: true }");
    QVERIFY(chip);
    QAccessibleInterface *interface = interfaceOf(chip.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::StaticText);
    QVERIFY(interface->state().selected);
    QVERIFY(!interface->state().checkable);
    QVERIFY(!hasPress(interface));
    QVERIFY(interface->state().readOnly);
    chip->setProperty("interactive", true);
    QVERIFY(!interface->state().readOnly);
    QCOMPARE(interface->role(), QAccessible::Button);
    QVERIFY(interface->state().checkable);
    QVERIFY(interface->state().checked);
    QVERIFY(interface->state().focusable);
}

// chip.dart:1421-1423 with input_chip.dart:270
void tst_ChipsAccessible::disabledInputChipHasItsTooltip()
{
    const std::unique_ptr<QQuickItem> chip =
            create("InputChip { text: \"Jazz\"; tooltip: \"A genre\"; enabled: false }");
    QVERIFY(chip);
    QAccessibleInterface *interface = interfaceOf(chip.get());
    QVERIFY(interface);
    QVERIFY(interface->state().disabled);
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("A genre"));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_ChipsAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_chipsaccessible.moc"
