// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QGuiApplication>
#include <QtTest/QTest>
#include <QtCore/QRegularExpression>

#include <memory>

// A Menu and a MenuBar in the delegate of a Repeater or a ListView. Their templates make the entry
// of a submenu and the item of a menu while the delegate is still being made, and with a number or
// an array as the model Math is undefined for them then (MenuParts.larger()). Each has the sizes it
// has outside of a delegate, as soon as the delegate is there.
//
// Only the first one in an engine shows it. Once a binding has found Math, it keeps the place where
// it was (Qt 6.11.3: qv4qmlcontext.cpp, lookupInGlobalObject()) for every object of its file, and
// asks no context again. So each page is the first thing of the module that its engine makes, and
// the page outside of a delegate, which it is compared with, has another engine. Engines share no
// such places: each has its own units with their lookups (qv4engine.cpp, insertCompilationUnit();
// qv4executablecompilationunit.cpp, runtimeLookups). With MATERIAL3_OUTSIDE_FIRST=1 the page
// outside is made first in the same engine, and the test then passes whatever is wrong: the proof
// that this is the reason, and nothing to test with.
//
// With the bindings that qmlcachegen has compiled only the implicitWidth and the expressiveHeight()
// of a MenuItem can be wrong; the other sizes can where Qt does not use the compiled ones
// (MenuParts.larger() says when). To test those too, run this with QML_DISABLE_DISK_CACHE=1.
//
// No "ComponentBehavior: Bound" in the pages: a delegate that is bound does not have the model's
// item in its context (qqmldelegatemodel.cpp, cp->isBound()), and nothing would be tested.
class tst_MenuDelegate : public QObject
{
    Q_OBJECT

private slots:
    void sizes_data();
    void sizes();
};

// An engine of its own, and what it warns of
class Pages
{
public:
    Pages()
    {
        QObject::connect(&m_engine, &QQmlEngine::warnings, &m_engine,
                         [this](const QList<QQmlError> &errors) {
                             for (const QQmlError &error : errors)
                                 m_warnings << error.toString();
                         });
    }

    // The sizes of the first entry or item as soon as the page is there, and later: the implicit
    // width and height and the vertical padding, of an item also the implicit height of its content
    QString sizesOf(const QByteArray &scene)
    {
        QQmlComponent component(&m_engine);
        component.setData("import QtQuick\nimport QtQuick.Templates as T\nimport Material3\n"
                          "Item { width: 200; height: 200\n"
                          // The app's own type of a menu: its Theme is there before an entry is
                          // made. What a page sets on its Menu comes after the entries.
                          "component ExpressiveMenu: Menu {\n"
                          "Theme.styleVariant: Theme.Material3Expressive }\n"
                          + scene + " }",
                          QUrl(QStringLiteral("qrc:/menudelegate/Scene.qml")));
        // A menu opens in a window only, which is not shown. The view makes its delegates at the
        // completion, and they are in the window from the start.
        QQuickWindow window;
        window.resize(400, 400);
        const std::unique_ptr<QObject> root(component.beginCreate(m_engine.rootContext()));
        auto *item = qobject_cast<QQuickItem *>(root.get());
        if (item) {
            item->setParentItem(window.contentItem());
            component.completeCreate();
        }
        QQuickItem *page = find(item);
        if (!page) {
            m_warnings << QStringLiteral("no page ") + component.errorString();
            return {};
        }
        QTest::qWait(20);
        QVariant later;
        QMetaObject::invokeMethod(page, "sizes", Q_RETURN_ARG(QVariant, later));
        return page->property("early").toString() + QStringLiteral(", later ") + later.toString();
    }

    QStringList warnings() const { return m_warnings; }

private:
    static QQuickItem *find(QQuickItem *item)
    {
        if (!item || item->objectName() == QLatin1String("page"))
            return item;
        const QList<QQuickItem *> children = item->childItems();
        for (QQuickItem *child : children) {
            if (QQuickItem *page = find(child))
                return page;
        }
        return nullptr;
    }

    QStringList m_warnings; // the engine may still warn while it goes
    QQmlEngine m_engine;
};

// The page of one entry or item, first
static QByteArray page(const QByteArray &first, const QByteArray &more, const QByteArray &menu)
{
    return "Item { objectName: \"page\"; width: 100; height: 100\n"
           "property string early\n"
           "function sizes() {\n"
           "const one = " + first + ";\n"
           "return [one.implicitWidth, one.implicitHeight, one.verticalPadding" + more
           + "].join(\" \") }\n"
             "Component.onCompleted: early = sizes()\n"
           + menu + " }";
}

// The page of a menu with several entries, which opens when the page is there
static QByteArray openPage(const QByteArray &menu, const QByteArray &open,
                           const QByteArray &content)
{
    return "Item { objectName: \"page\"; width: 100; height: 100\n"
           "property string early\n"
           "function sizes() {\n"
           "const all = [];\n"
           "for (let i = 0; i < " + menu + ".count; ++i) {\n"
           "const one = " + menu + ".itemAt(i);\n"
           "all.push(one.implicitWidth, one.implicitHeight, one.verticalPadding) }\n"
           "return all.join(\" \") }\n"
           "Component.onCompleted: { early = sizes(); " + open + " }\n"
           + content + " }";
}

void tst_MenuDelegate::sizes_data()
{
    QTest::addColumn<QByteArray>("page");
    QTest::addColumn<QByteArray>("view");
    QTest::addColumn<QByteArray>("model");

    const QByteArray expressive = "Theme.styleVariant: Theme.Material3Expressive\n";
    const QByteArray submenu = "Menu { title: \"A submenu with a long title\"\n"
                               "MenuItem { text: \"One\" } }\n";
    const QByteArray menu = "Menu { id: menu\n" + submenu + "}\n";
    const QByteArray anchor = "MenuAnchor { id: anchor\nmenu: Menu {\n" + submenu + "} }\n";
    const QByteArray bar = "MenuBar { id: bar\n" + submenu + "}\n";
    // The app's background is lower than 48, the least height of the entry, so that a height that
    // is not evaluated is another one
    const QByteArray background = "background: Item { implicitHeight: 20 }\n";
    const QByteArray content = "contentItem: Item { implicitWidth: 100; implicitHeight: 10 }\n";
    const auto own = [&submenu](const QByteArray &parts) -> QByteArray {
        return "ExpressiveMenu { id: menu\ndelegate: MenuItem {\n" + parts + "}\n" + submenu
               + "}\n";
    };
    const QByteArray ofMenu = "menu.itemAt(0)";
    const QByteArray ofAnchor = "anchor.menu.itemAt(0)";
    const QByteArray ofBar = "bar.itemAt(0)";
    const QByteArray inItem = ", one.contentItem.implicitHeight";

    const std::pair<const char *, QByteArray> pages[] = {
        { "submenu", page(ofMenu, "", menu) },
        { "submenuExpressive", page(ofMenu, "", expressive + menu) },
        { "ownContent", page(ofMenu, "", own(content + background)) },
        { "ownBackground", page(ofMenu, "", own(background)) },
        { "anchor", page(ofAnchor, "", anchor) },
        { "anchorExpressive", page(ofAnchor, "", expressive + anchor) },
        { "bar", page(ofBar, inItem, bar) },
        { "barExpressive", page(ofBar, inItem, expressive + bar) },
    };
    const std::pair<const char *, QByteArray> models[] = { { "number", "1" },
                                                           { "array", "[\"a\"]" } };
    for (const auto &[name, page] : pages) {
        for (const char *view : { "Repeater", "ListView" }) {
            for (const auto &[kind, model] : models)
                QTest::addRow("%s/%s/%s", name, view, kind) << page << QByteArray(view) << model;
        }
    }

    // What an entry can have, in a menu that opens as soon as the page is there, so that what is
    // seen of the entries is made too. The menu's delegate gives it to the entries of the action
    // and of the submenu as well, which the template makes early.
    const auto entries = [&submenu](const QByteArray &has) -> QByteArray {
        return "delegate: MenuItem { " + has + " }\n"
               "MenuItem { text: \"An entry with a long text\"; " + has + " }\n"
               "T.Action { text: \"Another\" }\n" + submenu;
    };
    const QByteArray several = "MenuItem { text: \"An entry with a long text\" }\n"
                               "T.Action { text: \"Another\" }\n" + submenu;
    const std::pair<const char *, QByteArray> kinds[] = {
        { "plain", several },
        { "icon", entries("icon.name: \"add\"") },
        { "trailing", entries("trailingText: \"Ctrl+O\"; trailingIcon: \"add\"") },
        { "checkable", entries("checkable: true; checked: true") },
        { "disabled", entries("enabled: false") },
        { "supporting", entries("supportingText: \"What it does\"") },
        { "separator", several + "MenuSeparator {}\nT.Action { text: \"Last\" }\n" },
        { "group", "MenuGroup { title: \"Edit\"\n" + several + "}\n"
                   "MenuGroup { T.Action { text: \"Last\" } }\n" },
    };
    const std::pair<const char *, QByteArray> levels[] = { { "", "Menu" },
                                                           { "Expressive", "ExpressiveMenu" } };
    for (const auto &[kind, content] : kinds) {
        for (const auto &[level, type] : levels) {
            const QByteArray theme = *level ? expressive : QByteArray();
            const std::pair<const char *, QByteArray> owners[] = {
                { "popup", openPage("menu", "", theme + type + " { id: menu; visible: true\n"
                                                    + content + "}\n") },
                { "anchor", openPage("anchor.menu", "anchor.open()",
                                     theme + "MenuAnchor { id: anchor; width: 80; height: 40\n"
                                             "menu: "
                                             + type + " {\n" + content + "} }\n") },
                { "bar", openPage("bar.menuAt(0)", "bar.itemAt(0).triggered()",
                                  theme + "MenuBar { id: bar\n" + type + " { title: \"File\"\n"
                                          + content + "} }\n") },
            };
            for (const auto &[owner, page] : owners)
                QTest::addRow("%s%s-%s/Repeater/number", owner, level, kind)
                        << page << QByteArray("Repeater") << QByteArray("1");
        }
    }
}

void tst_MenuDelegate::sizes()
{
    QFETCH(QByteArray, page);
    QFETCH(QByteArray, view);
    QFETCH(QByteArray, model);
    // Any other message that names a file of the module; Qt's own, as of the fonts, are none
    QTest::failOnWarning(QRegularExpression(QStringLiteral("/Material3/")));

    Pages inside;
    if (qEnvironmentVariableIsSet("MATERIAL3_OUTSIDE_FIRST"))
        inside.sizesOf(page);
    const QString sizes = inside.sizesOf(view + " { width: 100; height: 100; model: " + model
                                       + "\ndelegate: " + page + " }");
    Pages outside;
    const QString expected = outside.sizesOf(page);
    QCOMPARE(outside.warnings(), QStringList());
    const auto areSizes = [](const QString &text) {
        const QStringList parts = text.split(u' ');
        return parts.size() >= 3 && parts[0].toDouble() > 60 && parts[1].toDouble() >= 40;
    };
    const QString later = QStringLiteral(", later ");
    QVERIFY2(areSizes(expected.section(later, 1)), qPrintable(expected));
    // The entries of a MenuGroup may come after the page only, in a menu that an anchor or a bar
    // has: they are none of those that the template makes early
    const QByteArray tag = QTest::currentDataTag();
    if (tag.startsWith("popup") || !tag.contains("-group/"))
        QVERIFY2(areSizes(expected.section(later, 0, 0)), qPrintable(expected));

    QCOMPARE(sizes, expected);
    // also one that leaves the sizes right
    QCOMPARE(inside.warnings(), QStringList());
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_MenuDelegate test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_menudelegate.moc"
