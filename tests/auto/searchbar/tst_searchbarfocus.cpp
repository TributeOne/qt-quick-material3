// SPDX-License-Identifier: BSD-3-Clause
#include <QtCore/QScopeGuard>
#include <QtCore/QStringList>
#include <QtGui/QGuiApplication>
#include <QtGui/QStyleHints>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQuickControls2/QQuickStyle>
#include <QtTest/QTest>

#include <functional>
#include <memory>

// The Tab key through the search bar, as the source's row reads (search_anchor.dart:1923-1970):
// what in leading takes the focus, the text, what in trailing takes it, and Shift+Tab back. The
// source's app traverses in reading order (flutter: widgets/app.dart:1834-1835,
// widgets/focus_traversal.dart:1541-1566); the InkWell takes no focus (search_anchor.dart:1910).
// A program of its own, since the order is run under both of Qt's settings of the Tab key,
// which only C++ can set (QStyleHints::setTabFocusBehavior): every control, and text fields
// only (a setting of macOS), where the buttons in the slots are no stops and a read-only bar is
// none either, as Qt's TextField.
class tst_SearchBarFocus : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void tabOrder_data();
    void tabOrder();
    void forcedFocus();
    void appKeysFirst_data();
    void appKeysFirst();
    void modifiersLeaveTheKey();

private:
    bool load(const QByteArray &bar);
    QQuickItem *find(const QString &name) const;
    QString focused() const;
    static QScopeGuard<std::function<void()>> setTabFocus(Qt::TabFocusBehavior behavior);

    std::unique_ptr<QQuickView> m_view;
    std::unique_ptr<QQuickItem> m_root;
};

void tst_SearchBarFocus::initTestCase()
{
    m_view = std::make_unique<QQuickView>();
    m_view->resize(400, 300);
    m_view->show();
    m_view->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(m_view.get()));
}

void tst_SearchBarFocus::cleanup()
{
    m_root.reset();
}

// A text input before the bar and one after it, each a stop under both settings, with the bar
// between them; bar is the inside of the SearchBar
bool tst_SearchBarFocus::load(const QByteArray &bar)
{
    m_root.reset();
    QQmlComponent component(m_view->engine());
    component.setData("import QtQuick\nimport Material3\nItem {\nwidth: 400; height: 300\n"
                      "TextInput { id: before; objectName: \"before\"; width: 100; height: 20; "
                      "activeFocusOnTab: true; text: \"before\" }\n"
                      "SearchBar { id: bar; objectName: \"bar\"; y: 40; width: 360\n"
                      + bar
                      + "}\n"
                        "TextInput { id: after; objectName: \"after\"; y: 120; width: 100; "
                        "height: 20; activeFocusOnTab: true; text: \"after\" } }",
                      QUrl());
    m_root.reset(qobject_cast<QQuickItem *>(component.create()));
    if (!m_root) {
        qWarning() << component.errorString();
        return false;
    }
    m_root->setParentItem(m_view->contentItem());
    return true;
}

QQuickItem *tst_SearchBarFocus::find(const QString &name) const
{
    if (m_root->objectName() == name)
        return m_root.get();
    return m_root->findChild<QQuickItem *>(name);
}

// The objectName of the item with the active focus, or of its nearest named ancestor
QString tst_SearchBarFocus::focused() const
{
    for (QQuickItem *item = m_view->activeFocusItem(); item; item = item->parentItem()) {
        if (!item->objectName().isEmpty())
            return item->objectName();
    }
    return QString();
}

QScopeGuard<std::function<void()>> tst_SearchBarFocus::setTabFocus(Qt::TabFocusBehavior behavior)
{
    QStyleHints *hints = QGuiApplication::styleHints();
    const Qt::TabFocusBehavior before = hints->tabFocusBehavior();
    hints->setTabFocusBehavior(behavior);
    return qScopeGuard(std::function<void()>([hints, before] { hints->setTabFocusBehavior(before); }));
}

void tst_SearchBarFocus::tabOrder_data()
{
    QTest::addColumn<int>("behavior");
    QTest::addColumn<int>("leading");
    QTest::addColumn<int>("trailing");
    QTest::addColumn<QByteArray>("state");
    QTest::addColumn<QStringList>("order");

    const struct
    {
        const char *tag;
        int behavior;
    } behaviors[] = { { "all controls", Qt::TabFocusAllControls },
                      { "text fields", Qt::TabFocusTextControls } };
    for (const auto &setting : behaviors) {
        const bool all = setting.behavior == Qt::TabFocusAllControls;
        const auto row = [&](const char *tag, int leading, int trailing, const QByteArray &state,
                             const QStringList &order) {
            QTest::addRow("%s, %s", setting.tag, tag)
                    << setting.behavior << leading << trailing << state << order;
        };
        const QString before = QStringLiteral("before");
        const QString bar = QStringLiteral("bar");
        const QString after = QStringLiteral("after");
        const QStringList l0 = all ? QStringList { QStringLiteral("leading0") } : QStringList();
        const QStringList l1 = all ? QStringList { QStringLiteral("leading1") } : QStringList();
        const QStringList t0 = all ? QStringList { QStringLiteral("trailing0") } : QStringList();
        const QStringList t1 = all ? QStringList { QStringLiteral("trailing1") } : QStringList();
        row("no slots", 0, 0, {}, { before, bar, after });
        row("one leading", 1, 0, {}, QStringList { before } + l0 + QStringList { bar, after });
        row("one trailing", 0, 1, {}, QStringList { before, bar } + t0 + QStringList { after });
        row("one each", 1, 1, {}, QStringList { before } + l0 + QStringList { bar } + t0 + QStringList { after });
        row("two leading", 2, 0, {}, QStringList { before } + l0 + l1 + QStringList { bar, after });
        row("two trailing", 0, 2, {}, QStringList { before, bar } + t0 + t1 + QStringList { after });
        row("two each", 2, 2, {},
            QStringList { before } + l0 + l1 + QStringList { bar } + t0 + t1 + QStringList { after });
        // a disabled bar is no stop, and nothing in it is one (Qt's chain does not go into a
        // disabled item, qquickitem.cpp, nextPrevItemInTabFocusChain())
        row("disabled", 1, 1, "enabled: false", { before, after });
        // a read-only bar is a stop where every control is one, and none where only text fields
        // are, as Qt's TextField (qquickitem.cpp, QQuickItemPrivate::canAcceptTabFocus())
        row("read-only", 1, 1, "readOnly: true",
            all ? QStringList { before } + l0 + QStringList { bar } + t0 + QStringList { after }
                : QStringList { before, after });
        // an app that makes the bar itself a stop gets Qt's own chain, the bar before its slots,
        // and no loop of Shift+Tab between the bar and leading
        row("activeFocusOnTab", 1, 1, "activeFocusOnTab: true",
            QStringList { before, bar } + l0 + t0 + QStringList { after });
    }
}

void tst_SearchBarFocus::tabOrder()
{
    QFETCH(int, behavior);
    QFETCH(int, leading);
    QFETCH(int, trailing);
    QFETCH(QByteArray, state);
    QFETCH(QStringList, order);
    const auto restore = setTabFocus(Qt::TabFocusBehavior(behavior));

    QByteArray bar = state + "\n";
    if (leading == 1)
        bar += "leading: IconButton { objectName: \"leading0\"; icon.name: \"menu\" }\n";
    else if (leading == 2)
        bar += "leading: Row { IconButton { objectName: \"leading0\"; icon.name: \"menu\" }\n"
               "IconButton { objectName: \"leading1\"; icon.name: \"menu\" } }\n";
    bar += "trailing: [";
    for (int i = 0; i < trailing; ++i)
        bar += (i > 0 ? ", " : "") + QByteArray("IconButton { objectName: \"trailing")
                + QByteArray::number(i) + "\"; icon.name: \"close\" }";
    bar += "]\n";
    QVERIFY(load(bar));

    find(order.first())->forceActiveFocus(Qt::TabFocusReason);
    for (qsizetype i = 1; i < order.size(); ++i) {
        QTest::keyClick(m_view.get(), Qt::Key_Tab);
        QCOMPARE(focused(), order.at(i));
        if (order.at(i) == QLatin1String("bar"))
            QCOMPARE(find(QStringLiteral("bar"))->property("focusReason").toInt(), int(Qt::TabFocusReason));
    }
    for (qsizetype i = order.size() - 2; i >= 0; --i) {
        QTest::keyClick(m_view.get(), Qt::Key_Backtab, Qt::ShiftModifier);
        QCOMPARE(focused(), order.at(i));
        if (order.at(i) == QLatin1String("bar"))
            QCOMPARE(find(QStringLiteral("bar"))->property("focusReason").toInt(), int(Qt::BacktabFocusReason));
    }
}

// forceActiveFocus() on the bar gives the text the focus, and Tab and Shift+Tab go on from the
// text as from a bar that the Tab key reached
void tst_SearchBarFocus::forcedFocus()
{
    const auto restore = setTabFocus(Qt::TabFocusAllControls);
    QVERIFY(load("leading: IconButton { objectName: \"leading0\"; icon.name: \"menu\" }\n"
                 "trailing: [IconButton { objectName: \"trailing0\"; icon.name: \"close\" }]\n"));
    QQuickItem *bar = find(QStringLiteral("bar"));
    bar->forceActiveFocus();
    QCOMPARE(m_view->activeFocusItem(), bar);
    QCOMPARE(bar->property("focusReason").toInt(), int(Qt::OtherFocusReason));
    QTest::keyClick(m_view.get(), Qt::Key_Tab);
    QCOMPARE(focused(), QStringLiteral("trailing0"));
    bar->forceActiveFocus();
    QTest::keyClick(m_view.get(), Qt::Key_Backtab, Qt::ShiftModifier);
    QCOMPARE(focused(), QStringLiteral("leading0"));
}

void tst_SearchBarFocus::appKeysFirst_data()
{
    QTest::addColumn<QByteArray>("handler");
    QTest::addColumn<int>("key");
    QTest::addColumn<QString>("focus");
    QTest::addColumn<bool>("seen");

    const QString bar = QStringLiteral("bar");
    QTest::newRow("Keys.onTabPressed takes it")
            << QByteArray("Keys.onTabPressed: event => { ++seen; inBar = activeFocus }")
            << int(Qt::Key_Tab) << bar << true;
    QTest::newRow("Keys.onTabPressed leaves it")
            << QByteArray("Keys.onTabPressed: event => { ++seen; inBar = activeFocus; event.accepted = false }")
            << int(Qt::Key_Tab) << QStringLiteral("trailing0") << true;
    QTest::newRow("Keys.onBacktabPressed takes it")
            << QByteArray("Keys.onBacktabPressed: event => { ++seen; inBar = activeFocus }")
            << int(Qt::Key_Backtab) << bar << true;
    QTest::newRow("Keys.onPressed takes it")
            << QByteArray("Keys.onPressed: event => { if (event.key === Qt.Key_Tab) { ++seen; inBar = activeFocus; event.accepted = true } }")
            << int(Qt::Key_Tab) << bar << true;
    QTest::newRow("Keys.onPressed leaves it")
            << QByteArray("Keys.onPressed: event => { if (event.key === Qt.Key_Tab) { ++seen; inBar = activeFocus } }")
            << int(Qt::Key_Tab) << QStringLiteral("trailing0") << true;
    QTest::newRow("Keys after the item take it")
            << QByteArray("Keys.priority: Keys.AfterItem\nKeys.onTabPressed: event => { ++seen; inBar = activeFocus }")
            << int(Qt::Key_Tab) << bar << true;
    QTest::newRow("KeyNavigation.tab")
            << QByteArray("KeyNavigation.tab: after") << int(Qt::Key_Tab) << QStringLiteral("after")
            << false;
    QTest::newRow("KeyNavigation.backtab")
            << QByteArray("KeyNavigation.backtab: before") << int(Qt::Key_Backtab)
            << QStringLiteral("before") << false;
}

// An app's own handling of the Tab key on the bar comes first, as on Qt's TextField: a Keys
// handler sees the key while the bar has the focus and keeps it there by accepting it, and
// KeyNavigation sends the focus where the app wants it
void tst_SearchBarFocus::appKeysFirst()
{
    QFETCH(QByteArray, handler);
    QFETCH(int, key);
    QFETCH(QString, focus);
    QFETCH(bool, seen);
    const auto restore = setTabFocus(Qt::TabFocusAllControls);
    QVERIFY(load("property int seen: 0\nproperty bool inBar: false\n" + handler + "\n"
                 "leading: IconButton { objectName: \"leading0\"; icon.name: \"menu\" }\n"
                 "trailing: [IconButton { objectName: \"trailing0\"; icon.name: \"close\" }]\n"));
    QQuickItem *bar = find(QStringLiteral("bar"));
    bar->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(m_view.get(), Qt::Key(key),
                    key == Qt::Key_Backtab ? Qt::ShiftModifier : Qt::NoModifier);
    QCOMPARE(focused(), focus);
    QCOMPARE(bar->property("seen").toInt(), seen ? 1 : 0);
    if (seen)
        QVERIFY2(bar->property("inBar").toBool(), "the handler ran while the bar had the focus");
}

// Tab with Control or Alt is not for the chain, as in Qt's own (qquickitem.cpp,
// QQuickItemPrivate::deliverKeyEvent())
void tst_SearchBarFocus::modifiersLeaveTheKey()
{
    const auto restore = setTabFocus(Qt::TabFocusAllControls);
    QVERIFY(load("trailing: [IconButton { objectName: \"trailing0\"; icon.name: \"close\" }]\n"));
    QQuickItem *bar = find(QStringLiteral("bar"));
    bar->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(m_view.get(), Qt::Key_Tab, Qt::ControlModifier);
    QCOMPARE(focused(), QStringLiteral("bar"));
    QTest::keyClick(m_view.get(), Qt::Key_Tab, Qt::AltModifier);
    QCOMPARE(focused(), QStringLiteral("bar"));
    QTest::keyClick(m_view.get(), Qt::Key_Backtab, Qt::ShiftModifier | Qt::ControlModifier);
    QCOMPARE(focused(), QStringLiteral("bar"));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_SearchBarFocus test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_searchbarfocus.moc"
