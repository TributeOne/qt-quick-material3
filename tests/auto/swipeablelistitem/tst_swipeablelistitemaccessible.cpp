// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtGui/QStyleHints>
#include <QtTest/QTest>
#include <QtCore/QScopeGuard>

#include <memory>

// A swipeable row as assistive technology and the keyboard see it. The buttons of a side are
// reachable only while that side is revealed: a closed side is out of the accessibility tree
// and out of the Tab chain, without anything the app sets on its buttons. Qt Quick gives an
// item its role and its name only while accessibility is in use, so this is a program of its
// own that switches it on before anything is loaded.
//
// What is found under the row is what the platforms show: macOS and iOS leave out an element
// whose state is invisible, iOS with all that is below it (Qt 6.11.3: qcocoaaccessibility.mm,
// shouldBeIgnored(); quiview_accessibility.mm, createAccessibleContainer:).
class tst_SwipeableListItemAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void closedSidesAreNotFound();
    void openSideIsFound();
    void tabSkipsAClosedSide();
    void contentIsGoneAtThePrimaryAction();

private:
    std::unique_ptr<QQuickItem> create();
    static QStringList namesUnder(QQuickItem *item);
    static void go(QQuickItem *scene, int state, int side);
    QStringList tabChain(QQuickItem *scene);

    QQuickView m_view;
};

static const QByteArray scene =
        "Column { width: 400\n"
        "function go(state, side) { row.setSwipeState(state, side > 0 ? startLayout"
        " : side < 0 ? endLayout : null, false) }\n"
        "TextButton { objectName: \"before\"; text: \"Before\" }\n"
        "SwipeableListItem { id: row; objectName: \"row\"; width: 400\n"
        "swipeableItem: ListTile { objectName: \"tile\"; title: \"Track\"; onClicked: {} }\n"
        "startRevealLayout: ListItemRevealLayout { id: startLayout\n"
        "primaryActionSwipeMode: ListItemRevealLayout.Indirect\n"
        "IconButton { objectName: \"playNext\"; text: \"Play next\"; implicitWidth: 64\n"
        "height: parent.height; icon.name: \"playlist_play\" }\n"
        "IconButton { objectName: \"addToQueue\"; text: \"Add to queue\"; implicitWidth: 64\n"
        "height: parent.height; icon.name: \"queue_music\" } }\n"
        "endRevealLayout: ListItemRevealLayout { id: endLayout\n"
        "IconButton { objectName: \"addToPlaylist\"; text: \"Add to playlist\"\n"
        "implicitWidth: 64; height: parent.height; icon.name: \"playlist_add\" } } }\n"
        "TextButton { objectName: \"after\"; text: \"After\" } }";

static const QStringList allButtons { QStringLiteral("Play next"), QStringLiteral("Add to queue"),
                                      QStringLiteral("Add to playlist") };

enum { Closed = 3, Open = 4, Primary = 5 };

void tst_SwipeableListItemAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(400, 300);
    m_view.show();
    m_view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&m_view));
}

std::unique_ptr<QQuickItem> tst_SwipeableListItemAccessible::create()
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n" + scene, QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    return item;
}

// The names of the elements below the item that are not invisible, as the platforms take them
static void collect(QAccessibleInterface *interface, QStringList *names)
{
    for (int i = 0; i < interface->childCount(); ++i) {
        QAccessibleInterface *child = interface->child(i);
        if (!child || child->state().invisible)
            continue;
        const QString name = child->text(QAccessible::Name);
        if (!name.isEmpty())
            names->append(name);
        collect(child, names);
    }
}

QStringList tst_SwipeableListItemAccessible::namesUnder(QQuickItem *item)
{
    QStringList names;
    collect(QAccessible::queryAccessibleInterface(item), &names);
    return names;
}

void tst_SwipeableListItemAccessible::go(QQuickItem *scene, int state, int side)
{
    QVERIFY(QMetaObject::invokeMethod(scene, "go", Q_ARG(QVariant, state),
                                      Q_ARG(QVariant, side)));
}

// The object names of what Tab gives the focus to, from the button before the row to the one
// after it
QStringList tst_SwipeableListItemAccessible::tabChain(QQuickItem *scene)
{
    QStringList chain;
    QQuickItem *before = scene->findChild<QQuickItem *>(QStringLiteral("before"));
    before->forceActiveFocus(Qt::TabFocusReason);
    for (int i = 0; i < 10; ++i) {
        QTest::keyClick(&m_view, Qt::Key_Tab);
        QQuickItem *focus = m_view.activeFocusItem();
        // the control that has the focus, not an inner item of it
        while (focus && focus->objectName().isEmpty())
            focus = focus->parentItem();
        if (!focus)
            break;
        chain.append(focus->objectName());
        if (focus->objectName() == QLatin1String("after"))
            break;
    }
    return chain;
}

void tst_SwipeableListItemAccessible::closedSidesAreNotFound()
{
    const std::unique_ptr<QQuickItem> root = create();
    QVERIFY(root);
    QQuickItem *row = root->findChild<QQuickItem *>(QStringLiteral("row"));
    QVERIFY(row);
    const QStringList names = namesUnder(row);
    QVERIFY2(names.contains(QStringLiteral("Track")), qPrintable(names.join(u'|')));
    for (const QString &button : allButtons)
        QVERIFY2(!names.contains(button), qPrintable(names.join(u'|')));
}

void tst_SwipeableListItemAccessible::openSideIsFound()
{
    const std::unique_ptr<QQuickItem> root = create();
    QVERIFY(root);
    QQuickItem *row = root->findChild<QQuickItem *>(QStringLiteral("row"));
    go(root.get(), Open, 1);
    QStringList names = namesUnder(row);
    QVERIFY2(names.contains(QStringLiteral("Play next")), qPrintable(names.join(u'|')));
    QVERIFY2(names.contains(QStringLiteral("Add to queue")), qPrintable(names.join(u'|')));
    QVERIFY2(!names.contains(QStringLiteral("Add to playlist")), qPrintable(names.join(u'|')));

    go(root.get(), Open, -1);
    names = namesUnder(row);
    QVERIFY2(names.contains(QStringLiteral("Add to playlist")), qPrintable(names.join(u'|')));
    QVERIFY2(!names.contains(QStringLiteral("Play next")), qPrintable(names.join(u'|')));

    go(root.get(), Closed, 0);
    names = namesUnder(row);
    for (const QString &button : allButtons)
        QVERIFY2(!names.contains(button), qPrintable(names.join(u'|')));
}

// What the system lets the Tab key reach is no matter here: macOS without full keyboard access
// gives it only to text fields
static auto fullKeyboardAccess()
{
    QStyleHints *hints = QGuiApplication::styleHints();
    const Qt::TabFocusBehavior before = hints->tabFocusBehavior();
    hints->setTabFocusBehavior(Qt::TabFocusAllControls);
    return qScopeGuard([hints, before] { hints->setTabFocusBehavior(before); });
}

void tst_SwipeableListItemAccessible::tabSkipsAClosedSide()
{
    const auto restore = fullKeyboardAccess();
    const std::unique_ptr<QQuickItem> root = create();
    QVERIFY(root);
    QStringList chain = tabChain(root.get());
    QVERIFY2(chain.contains(QStringLiteral("after")), qPrintable(chain.join(u'|')));
    for (const char *button : { "playNext", "addToQueue", "addToPlaylist" })
        QVERIFY2(!chain.contains(QLatin1String(button)), qPrintable(chain.join(u'|')));

    // an open side's buttons are in the chain: the test can see them there
    go(root.get(), Open, 1);
    chain = tabChain(root.get());
    QVERIFY2(chain.contains(QStringLiteral("playNext")), qPrintable(chain.join(u'|')));
    QVERIFY2(chain.contains(QStringLiteral("addToQueue")), qPrintable(chain.join(u'|')));
    QVERIFY2(!chain.contains(QStringLiteral("addToPlaylist")), qPrintable(chain.join(u'|')));
}

// At the full swipe the content has faded out: assistive technology does not find it and Tab
// does not reach it, while the revealed buttons are there
void tst_SwipeableListItemAccessible::contentIsGoneAtThePrimaryAction()
{
    const auto restore = fullKeyboardAccess();
    const std::unique_ptr<QQuickItem> root = create();
    QVERIFY(root);
    QQuickItem *row = root->findChild<QQuickItem *>(QStringLiteral("row"));
    go(root.get(), Primary, 1);
    const QStringList names = namesUnder(row);
    QVERIFY2(!names.contains(QStringLiteral("Track")), qPrintable(names.join(u'|')));
    QVERIFY2(names.contains(QStringLiteral("Play next")), qPrintable(names.join(u'|')));
    const QStringList chain = tabChain(root.get());
    QVERIFY2(!chain.contains(QStringLiteral("tile")), qPrintable(chain.join(u'|')));
    QVERIFY2(chain.contains(QStringLiteral("playNext")), qPrintable(chain.join(u'|')));

    go(root.get(), Closed, 0);
    QVERIFY(tabChain(root.get()).contains(QStringLiteral("tile")));
}

QTEST_MAIN(tst_SwipeableListItemAccessible)

#include "tst_swipeablelistitemaccessible.moc"
