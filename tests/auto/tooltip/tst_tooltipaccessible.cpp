// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlProperty>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>

#include <memory>

// The message of a Tooltip as assistive technology sees it: the description of its target,
// Qt's counterpart of the tooltip of the source's semantics (tooltip.dart:601-604, 620;
// flutter 3.47.9: widgets/raw_tooltip.dart:866-873), and nothing with
// excludeFromSemantics. The target keeps its own name. Qt Quick Controls gives a control
// its role and its name only while accessibility is in use, so this is a program of its
// own that switches it on before anything is loaded.
//
// The components that carry a tooltip (IconButton, PopupMenuButton, BackButton,
// CloseButton, the segments of a SegmentedButton): an icon button without text is named by
// its tooltip (icon_button.dart:570-574), which is then not its description as well; a
// segment keeps its label as name and has its tooltip as description
// (segmented_button.dart:647-657).
class tst_TooltipAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void descriptionOfTheTarget();
    void iconButton();
    void popupMenuButton();
    void segment();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &qml);
    static QAccessibleInterface *findButton(QAccessibleInterface *parent, const QString &name);

    QQuickView m_view;
};

void tst_TooltipAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(360, 200);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_TooltipAccessible::create(const QByteArray &qml)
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

void tst_TooltipAccessible::descriptionOfTheTarget()
{
    const std::unique_ptr<QQuickItem> button = create(
            "OutlinedButton { text: \"Later\"\n"
            "property alias tooltip: tip\n"
            "Tooltip { id: tip; message: \"Later by 0.5 s\" } }");
    QVERIFY(button);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Later"));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Later by 0.5 s"));

    QObject *tooltip = QQmlProperty::read(button.get(), QStringLiteral("tooltip")).value<QObject *>();
    QVERIFY(tooltip);
    QVERIFY(tooltip->setProperty("excludeFromSemantics", true));
    QCOMPARE(interface->text(QAccessible::Description), QString());
    QVERIFY(tooltip->setProperty("excludeFromSemantics", false));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Later by 0.5 s"));
}

// The first shown button below parent, at any depth, with the name
QAccessibleInterface *tst_TooltipAccessible::findButton(QAccessibleInterface *parent,
                                                        const QString &name)
{
    for (int i = 0; i < parent->childCount(); ++i) {
        QAccessibleInterface *child = parent->child(i);
        if (!child || child->state().invisible)
            continue;
        if (child->role() == QAccessible::Button && child->text(QAccessible::Name) == name)
            return child;
        if (QAccessibleInterface *found = findButton(child, name))
            return found;
    }
    return nullptr;
}

void tst_TooltipAccessible::iconButton()
{
    const std::unique_ptr<QQuickItem> button =
            create("IconButton { icon.name: \"settings\"; tooltip: \"Settings\" }");
    QVERIFY(button);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
    QVERIFY(interface);
    QCOMPARE(interface->role(), QAccessible::Button);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Settings"));
    QCOMPARE(interface->text(QAccessible::Description), QString());

    // with a text of its own, the text is the name and the tooltip the description
    QVERIFY(button->setProperty("text", QStringLiteral("Preferences")));
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Preferences"));
    QCOMPARE(interface->text(QAccessible::Description), QStringLiteral("Settings"));

    const std::unique_ptr<QQuickItem> back = create("BackButton {}");
    QVERIFY(back);
    QAccessibleInterface *backInterface = QAccessible::queryAccessibleInterface(back.get());
    QCOMPARE(backInterface->text(QAccessible::Name), QStringLiteral("Back"));
    QCOMPARE(backInterface->text(QAccessible::Description), QString());
}

void tst_TooltipAccessible::popupMenuButton()
{
    const std::unique_ptr<QQuickItem> button =
            create("PopupMenuButton { MenuItem { text: \"Rename\" } }");
    QVERIFY(button);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
    QVERIFY(interface);
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("Show menu"));
    QVERIFY(button->setProperty("tooltip", QStringLiteral("More")));
    QCOMPARE(interface->text(QAccessible::Name), QStringLiteral("More"));
}

void tst_TooltipAccessible::segment()
{
    const std::unique_ptr<QQuickItem> button = create(
            "SegmentedButton { selected: [0]\n"
            "ButtonSegment { label: \"Week\"; tooltip: \"Days of the week\" }\n"
            "ButtonSegment { label: \"Month\" } }");
    QVERIFY(button);
    QAccessibleInterface *interface = QAccessible::queryAccessibleInterface(button.get());
    QVERIFY(interface);
    QAccessibleInterface *week = findButton(interface, QStringLiteral("Week"));
    QVERIFY(week);
    QCOMPARE(week->text(QAccessible::Description), QStringLiteral("Days of the week"));
    QAccessibleInterface *month = findButton(interface, QStringLiteral("Month"));
    QVERIFY(month);
    QCOMPARE(month->text(QAccessible::Description), QString());
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    tst_TooltipAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_tooltipaccessible.moc"
