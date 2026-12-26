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

// The buttons as assistive technology sees them. Qt Quick Controls gives a control its
// role and its name only while accessibility is in use, so this is a program of its own
// that switches it on before anything is loaded.
class tst_ButtonsAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void roleAndName_data();
    void roleAndName();
    void toggleIconButton();
    void toggleLabelButton_data();
    void toggleLabelButton();
    void checkableWithMaterialThree_data();
    void checkableWithMaterialThree();
    void levelChanges_data();
    void levelChanges();
    void checkableTextButton();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);

    QQuickView m_view;
};

void tst_ButtonsAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(300, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_ButtonsAccessible::create(const QByteArray &qml)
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

void tst_ButtonsAccessible::roleAndName_data()
{
    QTest::addColumn<QByteArray>("qml");

    QTest::newRow("text") << QByteArray("TextButton { text: \"Save\"; icon.name: \"add\" }");
    QTest::newRow("filled") << QByteArray("FilledButton { text: \"Save\" }");
    QTest::newRow("tonal") << QByteArray("FilledButton { text: \"Save\"; tonal: true }");
    QTest::newRow("outlined") << QByteArray("OutlinedButton { text: \"Save\" }");
    // the text of an icon button is its name and nothing else
    QTest::newRow("icon") << QByteArray("IconButton { text: \"Save\"; icon.name: \"add\" }");
}

void tst_ButtonsAccessible::roleAndName()
{
    QFETCH(QByteArray, qml);

    const std::unique_ptr<QQuickItem> button = create(qml);
    QVERIFY(button);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Save"));
    QVERIFY(interface->state().focusable);
    QVERIFY(!interface->state().disabled);
    QVERIFY(!interface->state().checkable);
    // neither the line of the label nor the icon is an element beside the button
    QCOMPARE(interface->childCount(), 0);

    button->setEnabled(false);
    QVERIFY(interface->state().disabled);
}

void tst_ButtonsAccessible::toggleIconButton()
{
    const std::unique_ptr<QQuickItem> button = create(
            "IconButton { text: \"Bookmark\"; icon.name: \"bookmark_border\"\n"
            "selectedIcon: \"bookmark\"; checkable: true }");
    QVERIFY(button);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
    QVERIFY(interface);
    // the source marks its toggle button as a button that is selected or not
    // (icon_button.dart:1025); Qt Quick Controls would make it a check box
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Bookmark"));
    QVERIFY(interface->state().checkable);
    QVERIFY(!interface->state().checked);
    QVERIFY(!interface->state().selected);
    QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checked"), true));
    QVERIFY(interface->state().checked);
    QVERIFY(interface->state().selected);
    QCOMPARE(interface->role(), QAccessible::Button);
    QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checked"), false));
    QVERIFY(!interface->state().selected);

    // a button that is not checkable is never selected
    QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checked"), true));
    QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checkable"), false));
    QVERIFY(!interface->state().selected);
    QCOMPARE(interface->role(), QAccessible::Button);
}

void tst_ButtonsAccessible::toggleLabelButton_data()
{
    QTest::addColumn<QByteArray>("qml");

    const QByteArray tail = "Theme.styleVariant: Theme.Material3Expressive; text: \"Bold\" }";
    QTest::newRow("filled") << "FilledButton { " + tail;
    QTest::newRow("tonal") << "FilledButton { tonal: true; " + tail;
    QTest::newRow("outlined") << "OutlinedButton { " + tail;
}

// With Theme.Material3Expressive a FilledButton or an OutlinedButton that is checkable is the
// source's toggle button, a button that is selected or not (button_style_button.dart:619-623).
// What tells so is made when the button is first checkable (ButtonToggle.qml), also when that
// is after the button was made, and when it is no longer checkable it is a plain button again.
void tst_ButtonsAccessible::toggleLabelButton()
{
    QFETCH(QByteArray, qml);

    for (const bool fromTheStart : { true, false }) {
        QByteArray source = qml;
        if (fromTheStart)
            source.insert(source.lastIndexOf('}'), "; checkable: true ");
        const std::unique_ptr<QQuickItem> button = create(source);
        QVERIFY(button);
        const auto *container = button->property("background").value<QQuickItem *>();
        QVERIFY(container);
        QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
        QVERIFY(interface);
        if (!fromTheStart) {
            QCOMPARE(interface->role(), QAccessible::Button);
            QVERIFY(!interface->state().checkable);
            QVERIFY(!container->property("toggle").value<QObject *>());
            QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checkable"), true));
        }
        QObject *toggle = container->property("toggle").value<QObject *>();
        QVERIFY(toggle);
        // Qt Quick Controls would make it a check box
        QCOMPARE(interface->role(), QAccessible::Button);
        QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Bold"));
        // every platform but iOS is told that it is checked (accessibility/TellsChecked.qml)
        QVERIFY(interface->state().checkable);
        QVERIFY(!interface->state().checked);
        QVERIFY(!interface->state().selected);
        QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checked"), true));
        QVERIFY(interface->state().checked);
        QVERIFY(interface->state().selected);
        QCOMPARE(interface->role(), QAccessible::Button);
        QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checked"), false));
        QVERIFY(!interface->state().checked);
        QVERIFY(!interface->state().selected);

        // iOS is told that it is selected, and that alone
        QVERIFY(QQmlProperty::write(toggle, QStringLiteral("platformTellsChecked"), false));
        QVERIFY(!interface->state().checkable);
        QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checked"), true));
        QVERIFY(interface->state().selected);
        QVERIFY(!interface->state().checkable);
        QVERIFY(!interface->state().checked);
        QVERIFY(QQmlProperty::write(toggle, QStringLiteral("platformTellsChecked"), true));
        QVERIFY(interface->state().checkable);
        QVERIFY(interface->state().checked);

        // a button that is not checkable is never selected
        QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checkable"), false));
        QVERIFY(!interface->state().selected);
        QVERIFY(!interface->state().checkable);
        QVERIFY(!interface->state().checked);
        QCOMPARE(interface->role(), QAccessible::Button);
        QCOMPARE(container->property("toggle").value<QObject *>(), toggle);
    }
}

void tst_ButtonsAccessible::checkableWithMaterialThree_data()
{
    QTest::addColumn<QByteArray>("qml");

    QTest::newRow("filled") << QByteArray("FilledButton { text: \"Bold\" }");
    QTest::newRow("tonal") << QByteArray("FilledButton { tonal: true; text: \"Bold\" }");
    QTest::newRow("outlined") << QByteArray("OutlinedButton { text: \"Bold\" }");
}

// With Theme.Material3 a checkable label button is what Qt Quick Controls makes of it, as it
// was before the buttons had a second level: nothing of the style tells of it. A button that
// is made checkable is a check box (qquickabstractbutton.cpp, accessibleRole()).
void tst_ButtonsAccessible::checkableWithMaterialThree()
{
    QFETCH(QByteArray, qml);

    for (const bool fromTheStart : { true, false }) {
        QByteArray source = qml;
        if (fromTheStart)
            source.insert(source.lastIndexOf('}'), "; checkable: true ");
        const std::unique_ptr<QQuickItem> button = create(source);
        QVERIFY(button);
        const auto *container = button->property("background").value<QQuickItem *>();
        QVERIFY(container);
        QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
        QVERIFY(interface);
        QCOMPARE(interface->role(), fromTheStart ? QAccessible::CheckBox : QAccessible::Button);
        QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checkable"), true));
        QVERIFY(!container->property("toggle").value<QObject *>());
        QCOMPARE(interface->role(), fromTheStart ? QAccessible::CheckBox : QAccessible::Button);
        QVERIFY(interface->state().checkable);
        QVERIFY(!interface->state().checked);
        QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checked"), true));
        QVERIFY(interface->state().checked);
        QVERIFY(!interface->state().selected);
        QVERIFY(QQmlProperty::write(button.get(), QStringLiteral("checkable"), false));
        QVERIFY(!interface->state().checkable);
        QVERIFY(!container->property("toggle").value<QObject *>());
    }
}

// The level may change while the button is there: with Theme.Material3Expressive the
// checkable button is a button that is selected or not, with Theme.Material3 it is again
// what Qt Quick Controls made of it, with the role it had
void tst_ButtonsAccessible::levelChanges_data()
{
    QTest::addColumn<bool>("checkableFromTheStart");
    QTest::newRow("made checkable") << true;
    QTest::newRow("checkable later") << false;
}

void tst_ButtonsAccessible::levelChanges()
{
    QFETCH(bool, checkableFromTheStart);
    const std::unique_ptr<QQuickItem> stage = create(
            QByteArray("Item { property bool expressive: false\n"
                       "Theme.styleVariant: expressive ? Theme.Material3Expressive"
                       " : Theme.Material3\n"
                       "FilledButton { objectName: \"button\"; text: \"Bold\"")
            + (checkableFromTheStart ? "; checkable: true" : "") + " } }");
    QVERIFY(stage);
    auto *button = stage->findChild<QQuickItem *>(QStringLiteral("button"));
    QVERIFY(button);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button);
    QVERIFY(interface);
    const QAccessible::Role plain = checkableFromTheStart ? QAccessible::CheckBox
                                                          : QAccessible::Button;
    QCOMPARE(interface->role(), plain);
    QVERIFY(QQmlProperty::write(button, QStringLiteral("checkable"), true));
    QVERIFY(QQmlProperty::write(button, QStringLiteral("checked"), true));
    QCOMPARE(interface->role(), plain);
    QVERIFY(interface->state().checked);
    QVERIFY(!interface->state().selected);

    for (int round = 0; round < 2; ++round) {
        QVERIFY(QQmlProperty::write(stage.get(), QStringLiteral("expressive"), true));
        QCOMPARE(interface->role(), QAccessible::Button);
        QVERIFY(interface->state().checkable);
        QVERIFY(interface->state().checked);
        QVERIFY(interface->state().selected);
        QVERIFY(QQmlProperty::write(button, QStringLiteral("checked"), false));
        QVERIFY(!interface->state().selected);
        QVERIFY(!interface->state().checked);
        QVERIFY(QQmlProperty::write(button, QStringLiteral("checked"), true));
        QVERIFY(interface->state().selected);

        QVERIFY(QQmlProperty::write(stage.get(), QStringLiteral("expressive"), false));
        QCOMPARE(interface->role(), plain);
        QVERIFY(interface->state().checkable);
        QVERIFY(interface->state().checked);
        QVERIFY(!interface->state().selected);
        // what Qt writes after that is what is told
        QVERIFY(QQmlProperty::write(button, QStringLiteral("checked"), false));
        QVERIFY(!interface->state().checked);
        QVERIFY(!interface->state().selected);
        QVERIFY(QQmlProperty::write(button, QStringLiteral("checkable"), false));
        QVERIFY(!interface->state().checkable);
        QVERIFY(QQmlProperty::write(button, QStringLiteral("checkable"), true));
        QVERIFY(QQmlProperty::write(button, QStringLiteral("checked"), true));
        QVERIFY(interface->state().checkable);
        QVERIFY(interface->state().checked);
        QCOMPARE(interface->role(), plain);
    }
}

// The source's TextButton has no isSelected (text_button.dart:105-124): a checkable one is
// what Qt Quick Controls makes of it, as before
void tst_ButtonsAccessible::checkableTextButton()
{
    const std::unique_ptr<QQuickItem> button = create(
            "TextButton { text: \"Bold\"; checkable: true }");
    QVERIFY(button);
    const auto *container = button->property("background").value<QQuickItem *>();
    QVERIFY(container);
    QVERIFY(!container->property("toggle").value<QObject *>());
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::CheckBox);
    QVERIFY(interface->state().checkable);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_ButtonsAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_accessible.moc"
