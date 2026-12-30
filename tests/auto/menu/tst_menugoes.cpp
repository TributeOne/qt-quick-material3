// SPDX-License-Identifier: BSD-3-Clause
#include <QtCore/QPointer>
#include <QtCore/QRegularExpression>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtTest/QTest>

#include <memory>

// An app that lets the page with a menu go in what the menu tells it: an entry closes the page. A
// Loader ends the context of the page at once and deletes it later, destroy() deletes it later.
// Any message of QML fails the test. For a DropdownMenu see tst_dropdownmenugoes.cpp.
class tst_MenuGoes : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void goes_data();
    void goes();

private:
    QQuickItem *seen(const QString &name) const;

    QQuickView m_view;
    std::unique_ptr<QQuickItem> m_root;
};

static QQuickItem *seenBelow(const QQuickItem *parent, const QString &name)
{
    const QList<QQuickItem *> children = parent->childItems();
    for (QQuickItem *child : children) {
        if (child->isVisible() && child->objectName() == name)
            return child;
        if (QQuickItem *found = seenBelow(child, name))
            return found;
    }
    return nullptr;
}

// Whether a popup is still in the window
static bool hasPopup(const QQuickItem *content)
{
    const QList<QQuickItem *> children = content->childItems();
    for (const QQuickItem *child : children) {
        if (!child->inherits("QQuickOverlay"))
            continue;
        const QList<QQuickItem *> popups = child->childItems();
        for (const QQuickItem *popup : popups) {
            if (popup->isVisible())
                return true;
        }
    }
    return false;
}

QQuickItem *tst_MenuGoes::seen(const QString &name) const
{
    return seenBelow(m_view.contentItem(), name);
}

void tst_MenuGoes::initTestCase()
{
    m_view.resize(400, 600);
    m_view.show();
    m_view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&m_view));
}

void tst_MenuGoes::cleanup()
{
    m_root.reset();
}

void tst_MenuGoes::goes_data()
{
    QTest::addColumn<QByteArray>("level");
    QTest::addColumn<QByteArray>("way");
    QTest::addColumn<QByteArray>("part");
    QTest::addColumn<QByteArray>("act");

    // HEAR and TRIGGERED are the places where the app hears something, function show() opens
    static const QByteArray entries =
            "MenuItem { objectName: \"entry\"; text: \"One\"; TRIGGERED }\n"
            "MenuItem { text: \"Two\" }\n";
    struct Part
    {
        const char *name;
        QByteArray qml;
        QList<QByteArray> opening; // signals on the way to an open menu
        QList<QByteArray> closing; // and to a closed one
        bool triggers;
    };
    const Part parts[] = {
        { "Menu", "function show() { menu.open() }\nMenu { id: menu; HEAR\n" + entries + "}",
          { "onAboutToShow", "onVisibleChanged", "onOpened" },
          { "onAboutToHide", "onVisibleChanged", "onClosed" },
          true },
        { "MenuAnchor",
          "function show() { anchor.open() }\n"
          "MenuAnchor { id: anchor; x: 40; y: 40; width: 80; height: 40; HEAR\n"
          "menu: Menu {\n" + entries + "} }",
          { "onIsOpenChanged", "onOpened" },
          { "onIsOpenChanged", "onClosed" },
          true },
        { "PopupMenuButton",
          "function show() { button.showButtonMenu() }\n"
          "PopupMenuButton { id: button; x: 40; y: 40; HEAR\n" + entries + "}",
          { "onMenuOpened" },
          { "onMenuCanceled" },
          true },
        { "MenuBar",
          "function show() { bar.itemAt(0).triggered() }\n"
          "MenuBar { id: bar; width: 300\nMenu { title: \"File\"; HEAR\n" + entries + "} }",
          { "onAboutToShow", "onVisibleChanged", "onOpened" },
          { "onAboutToHide", "onVisibleChanged", "onClosed" },
          true },
        { "submenu",
          "function show() { menu.open(); menu.currentIndex = 0 }\n"
          "Menu { id: menu\nMenu { title: \"Sub\"; HEAR\n" + entries + "} }",
          { "onVisibleChanged" },
          { "onAboutToHide", "onVisibleChanged" },
          true },
        { "SearchAnchor",
          "property Item bar: anchor.barItem\nfunction show() { anchor.openView() }\n"
          "Component { id: other; SearchBar { text: \"pear\" } }\n"
          "function change() { anchor.child = other.createObject(anchor) }\n"
          "SearchAnchor { id: anchor; x: 20; y: 30; width: 340; suggestions: [\"apple\"]; HEAR\n"
          "delegate: ListTile { objectName: \"entry\"; title: \"apple\"\n"
          "width: ListView.view.width\n"
          "onClicked: anchor.closeView(\"apple\") } }",
          { "onIsOpenChanged" },
          { "onIsOpenChanged", "onTextChanged" },
          false },
    };
    for (const char *level : { "Material3", "Material3Expressive" }) {
        for (const char *way : { "loader", "destroy" }) {
            for (const Part &part : parts) {
                const auto add = [&](const QByteArray &hear, const char *act) {
                    QByteArray qml = part.qml;
                    const bool triggered = hear == "onTriggered";
                    qml.replace("HEAR", triggered ? QByteArray() : hear + ": root.go()");
                    qml.replace("TRIGGERED", triggered ? "onTriggered: root.go()" : "");
                    QTest::addRow("%s, %s, %s, %s, %s", part.name, hear.constData(), act, way,
                                  level)
                            << QByteArray(level) << QByteArray(way) << qml << QByteArray(act);
                };
                for (const QByteArray &hear : part.opening)
                    add(hear, "open");
                for (const QByteArray &hear : part.closing) {
                    if (hear != "onMenuCanceled")
                        add(hear, "tap");
                    if (hear != "onTextChanged")
                        add(hear, "escape");
                }
                if (part.closing.contains("onTextChanged")) {
                    add("onTextChanged", "type");
                    add("onTextChanged", "a new bar");
                }
                if (part.triggers) {
                    add("onTriggered", "tap");
                    add("onTriggered", "return");
                }
            }
        }
    }
}

void tst_MenuGoes::goes()
{
    QFETCH(const QByteArray, level);
    QFETCH(const QByteArray, way);
    QFETCH(const QByteArray, part);
    QFETCH(const QByteArray, act);

    QQmlComponent component(m_view.engine());
    component.setData(
            "import QtQuick\nimport Material3\n"
            "Item { id: root; width: 400; height: 600\n"
            "property bool armed: false; property int heard: 0; property Item made: null\n"
            "property int reached: 0\n"
            "Theme.platform: Theme.MacOS; Theme.styleVariant: Theme." + level + "\n"
            "function go() {\n"
            "  if (!root.armed || root.heard++ > 0) return\n"
            "  if (loader.active) loader.active = false; else root.made.destroy() }\n"
            "Component { id: page; Item { objectName: \"page\"; width: 400; height: 600\n"
                    + part + " } }\n"
            "MouseArea { anchors.fill: parent; onPressed: root.reached += 1 }\n"
            "Loader { id: loader; active: false; sourceComponent: page }\n"
            "function make(way) {\n"
            "  if (way === \"loader\") loader.active = true\n"
            "  else root.made = page.createObject(root) } }",
            QUrl());
    m_root.reset(qobject_cast<QQuickItem *>(component.create()));
    QVERIFY2(m_root, qPrintable(component.errorString()));
    m_root->setParentItem(m_view.contentItem());
    QVERIFY(QMetaObject::invokeMethod(m_root.get(), "make",
                                      Q_ARG(QVariant, QString::fromLatin1(way))));
    QPointer<QQuickItem> page = seen(QStringLiteral("page"));
    QVERIFY(page);
    // the fonts of the machine are told of with the first text
    QVERIFY(!m_view.grabWindow().isNull());
    QTest::failOnWarning(QRegularExpression(QStringLiteral(".*")));

    const auto arm = [this] { m_root->setProperty("armed", true); };
    if (act == "open")
        arm();
    if (act == "a new bar")
        arm();
    if (act != "type")
        QVERIFY(QMetaObject::invokeMethod(page, act == "a new bar" ? "change" : "show"));
    if (act == "type") {
        auto *bar = page->property("bar").value<QQuickItem *>();
        QVERIFY(bar);
        bar->forceActiveFocus();
        arm();
        QTest::keyClick(&m_view, Qt::Key_A);
    } else if (act != "open" && act != "a new bar") {
        QPointer<QQuickItem> entry;
        QTRY_VERIFY(entry = seen(QStringLiteral("entry")));
        QTest::qWait(900); // it has opened
        QVERIFY(entry);
        arm();
        if (act == "tap") {
            QTest::mouseClick(&m_view, Qt::LeftButton, Qt::NoModifier,
                              entry->mapToScene(QPointF(entry->width() / 2, entry->height() / 2))
                                      .toPoint());
        } else if (act == "escape") {
            QTest::keyClick(&m_view, Qt::Key_Escape);
        } else {
            entry->forceActiveFocus();
            QVERIFY(entry->hasActiveFocus());
            QTest::keyClick(&m_view, Qt::Key_Return);
        }
    }
    QTRY_VERIFY(m_root->property("heard").toInt() > 0);
    QTRY_VERIFY(!page);
    // what was to come later: the animations and the popup's end
    QTest::qWait(500);
    QVERIFY(!m_view.grabWindow().isNull());
    QVERIFY(!hasPopup(m_view.contentItem()));
    // the window goes on, and nothing takes the press from what lies behind
    const int reached = m_root->property("reached").toInt();
    QTest::mouseClick(&m_view, Qt::LeftButton, Qt::NoModifier, QPoint(100, 60));
    QCOMPARE(m_root->property("reached").toInt(), reached + 1);
    QTest::keyClick(&m_view, Qt::Key_Return);
}

QTEST_MAIN(tst_MenuGoes)

#include "tst_menugoes.moc"
