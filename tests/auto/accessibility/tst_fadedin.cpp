// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "accessibility/fadedin.h"

#include <QtGui/QAccessible>

using Material3::FadedIn;

// A menu tells once, when it has opened, that its entries are there: iOS has to make its list
// of them anew (fadedin.h). What iOS does with it can be seen only there.
class tst_FadedIn : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void menu_data();
    void menu();
};

static QList<qreal> shown; // the opacity of the last entry at each telling
static QQuickItem *lastEntry = nullptr;
static QQuickItem *contents = nullptr;

static void record(QAccessibleEvent *event)
{
    if (event->type() != QAccessible::ObjectShow || !contents)
        return;
    const auto *item = qobject_cast<QQuickItem *>(event->object());
    if (!item || (item != contents && !contents->isAncestorOf(item)))
        return;
    // iOS' side of Qt drops an event without one
    if (event->accessibleInterface())
        shown << (lastEntry ? lastEntry->opacity() : -1.0);
}

void tst_FadedIn::init()
{
    shown.clear();
}

void tst_FadedIn::cleanup()
{
    FadedIn::needed = false;
    QAccessible::setActive(false);
    contents = nullptr;
    lastEntry = nullptr;
}

void tst_FadedIn::menu_data()
{
    QTest::addColumn<bool>("needed");
    QTest::addColumn<bool>("active");
    QTest::addColumn<int>("times");
    QTest::newRow("iOS with VoiceOver") << true << true << 1;
    QTest::newRow("iOS without") << true << false << 0;
    QTest::newRow("another platform") << false << true << 0;
}

void tst_FadedIn::menu()
{
    QFETCH(bool, needed);
    QFETCH(bool, active);
    QFETCH(int, times);
    SteppedScene scene("Item { width: 400; height: 500\n"
                       "Menu { objectName: \"menu\"; MenuItem { text: \"One\" }\n"
                       "MenuItem { text: \"Two\" } MenuItem { objectName: \"last\"; text: \"Three\" } } }");
    QVERIFY(scene.isValid());
    QObject *menu = scene.find<QObject>(QStringLiteral("menu"));
    QVERIFY(menu);
    QQuickItem *last = nullptr;
    QMetaObject::invokeMethod(menu, "itemAt", Q_RETURN_ARG(QQuickItem *, last), Q_ARG(int, 2));
    QVERIFY(last);

    FadedIn::needed = needed;
    QAccessible::setActive(active);
    const QAccessible::UpdateHandler before = QAccessible::installUpdateHandler(record);
    const auto restore = qScopeGuard([before] { QAccessible::installUpdateHandler(before); });
    lastEntry = last;
    contents = menu->property("contentItem").value<QQuickItem *>();
    QVERIFY(contents);

    QMetaObject::invokeMethod(menu, "open");
    shown.clear(); // what Qt tells itself, while nothing is seen yet
    scene.step(0);
    scene.step(150);
    QCOMPARE(shown.size(), 0);
    scene.step(200);
    scene.step(0);
    QCOMPARE(shown.size(), times);
    if (times > 0)
        QCOMPARE(shown.constFirst(), 1.0);
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_FadedIn>(argc, argv);
}

#include "tst_fadedin.moc"
