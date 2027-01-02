// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQml/QQmlProperty>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>
#include <QtCore/QScopeGuard>
#include <QtCore/QSet>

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
    void descriptionWithTooltipsOff();
    void iconButton();
    void popupMenuButton();
    void segment();
    void shownTooltipIsNoDialog_data();
    void shownTooltipIsNoDialog();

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

// Theme.tooltips off: the message stays the description, of a Tooltip's target and of an
// icon button beside its text, and the icon button without text is still named by it
void tst_TooltipAccessible::descriptionWithTooltipsOff()
{
    const std::unique_ptr<QQuickItem> row = create(
            "Row { Theme.tooltips: false\n"
            "property alias later: later\n"
            "property alias labelled: labelled\n"
            "property alias unlabelled: unlabelled\n"
            "OutlinedButton { id: later; text: \"Later\"\n"
            "Tooltip { message: \"Later by 0.5 s\" } }\n"
            "IconButton { id: labelled; icon.name: \"settings\"; text: \"Preferences\";"
            " tooltip: \"Settings\" }\n"
            "IconButton { id: unlabelled; icon.name: \"search\"; tooltip: \"Search\" } }");
    QVERIFY(row);
    const auto interfaceOf = [&row](const char *name) {
        QObject *item = QQmlProperty::read(row.get(), QString::fromLatin1(name)).value<QObject *>();
        return item ? QAccessible::queryAccessibleInterface(item) : nullptr;
    };
    QAccessibleInterface *later = interfaceOf("later");
    QVERIFY(later);
    QCOMPARE(later->text(QAccessible::Name), QStringLiteral("Later"));
    QCOMPARE(later->text(QAccessible::Description), QStringLiteral("Later by 0.5 s"));
    QAccessibleInterface *labelled = interfaceOf("labelled");
    QVERIFY(labelled);
    QCOMPARE(labelled->text(QAccessible::Name), QStringLiteral("Preferences"));
    QCOMPARE(labelled->text(QAccessible::Description), QStringLiteral("Settings"));
    QAccessibleInterface *unlabelled = interfaceOf("unlabelled");
    QVERIFY(unlabelled);
    QCOMPARE(unlabelled->text(QAccessible::Name), QStringLiteral("Search"));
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

// The roles of everything below an interface that is shown, and the texts of the static ones
static void collect(QAccessibleInterface *parent, QList<QAccessible::Role> *roles,
                    QStringList *texts)
{
    for (int i = 0; i < parent->childCount(); ++i) {
        QAccessibleInterface *child = parent->child(i);
        if (!child || child->state().invisible)
            continue;
        roles->append(child->role());
        if (child->role() == QAccessible::StaticText)
            texts->append(child->text(QAccessible::Name));
        collect(child, roles, texts);
    }
}

// The events that tell assistive technology of objects that are shown, and what comes after
// that until they are gone. Not what comes before: the item of a popup that is made while
// assistive technology listens is told of with the role of a dialog before any QML can say
// otherwise (Qt 6.11.3: QQuickPopupPrivate::init(), QQuickAccessibleAttached's constructor).
static QList<QAccessible::Role> toldRoles;
static QSet<QObject *> shownObjects;

static void recordRoles(QAccessibleEvent *event)
{
    switch (event->type()) {
    case QAccessible::ObjectShow:
        shownObjects.insert(event->object());
        break;
    case QAccessible::ObjectCreated:
    case QAccessible::ObjectHide:
    case QAccessible::ObjectDestroyed:
        break;
    default:
        return;
    }
    if (!shownObjects.contains(event->object()))
        return;
    if (QAccessibleInterface *interface = event->accessibleInterface())
        toldRoles.append(interface->role());
}

void tst_TooltipAccessible::shownTooltipIsNoDialog_data()
{
    QTest::addColumn<QByteArray>("qml");

    QTest::newRow("Tooltip") << QByteArray("OutlinedButton { text: \"Later\"\n"
                                           "Tooltip { message: \"Later by 0.5 s\" } }");
    QTest::newRow("IconButton") << QByteArray("IconButton { icon.name: \"add\"\n"
                                              "tooltip: \"Later by 0.5 s\" }");
}

// Qt gives every popup the role of a dialog, and iOS tells VoiceOver of a new screen when a
// dialog appears or goes (qiosplatformaccessibility.mm): a tooltip is none. The line of its
// message is a text, as in the source.
void tst_TooltipAccessible::shownTooltipIsNoDialog()
{
    QFETCH(QByteArray, qml);
    const std::unique_ptr<QQuickItem> button = create(qml);
    QVERIFY(button);
    button->setPosition({ 100, 40 });
    QAccessibleInterface *window = QAccessible::queryAccessibleInterface(&m_view);
    QVERIFY(window);

    toldRoles.clear();
    shownObjects.clear();
    const QAccessible::UpdateHandler before = QAccessible::installUpdateHandler(recordRoles);
    const auto restore = qScopeGuard([before] { QAccessible::installUpdateHandler(before); });
    QTest::mouseMove(&m_view, QPoint(5, 5));
    QTest::mouseMove(&m_view, button->mapToScene({ 10, 10 }).toPoint());

    QList<QAccessible::Role> roles;
    QStringList texts;
    QTRY_VERIFY((roles.clear(), texts.clear(), collect(window, &roles, &texts),
                 texts.contains(QStringLiteral("Later by 0.5 s"))));
    QVERIFY(!roles.contains(QAccessible::Dialog));
    QVERIFY(!roles.contains(QAccessible::ToolTip));

    QTest::mouseMove(&m_view, QPoint(5, 5));
    QTRY_VERIFY((roles.clear(), texts.clear(), collect(window, &roles, &texts),
                 !texts.contains(QStringLiteral("Later by 0.5 s"))));
    QVERIFY(!toldRoles.contains(QAccessible::Dialog));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    tst_TooltipAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_tooltipaccessible.moc"
