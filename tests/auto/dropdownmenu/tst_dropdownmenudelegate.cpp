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

// A DropdownMenu in the delegate of a Repeater or a ListView, the first thing of the module that
// its engine makes, which its page opens before it is complete. It has the sizes it has outside of
// a delegate, in an engine of its own, as soon as the delegate is there and once its menu is open.
// The models are those with which Math can be undefined for what is made with the delegate
// (MenuParts.larger()). DropdownMenu.qml asks for Math by its name, and has the same sizes.
// Why the engines are two, and why the pages have no "ComponentBehavior: Bound", is in
// tests/auto/menu/tst_menudelegate.cpp. With QML_DISABLE_DISK_CACHE=1 the bindings that Qt has not
// compiled are tested too.
class tst_DropdownMenuDelegate : public QObject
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

    // The sizes of the field, the button and the menu's entries as soon as the page is there, when
    // there are no entries yet, and later, when the menu is open
    QString sizesOf(const QByteArray &scene)
    {
        QQmlComponent component(&m_engine);
        component.setData("import QtQuick\nimport Material3\n"
                          "Item { width: 400; height: 400\n" + scene + " }",
                          QUrl(QStringLiteral("qrc:/dropdownmenudelegate/Scene.qml")));
        // A menu opens in a window only, which is not shown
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

static QByteArray page(const QByteArray &theme, const QByteArray &has)
{
    return "Item { objectName: \"page\"; width: 300; height: 100\n" + theme
           + "property string early\n"
             "function sizes() {\n"
             "const all = [one.isOpen, one.implicitWidth, one.implicitHeight,\n"
             "one.fieldItem.leftPadding, one.buttonItem?.x ?? 0];\n"
             "for (let i = 0; i < 2; ++i) {\n"
             "const entry = one.entryAt(i);\n"
             "if (entry) all.push(entry.implicitWidth, entry.implicitHeight, entry.height,\n"
             "entry.labelItem.width) }\n"
             "return all.join(\" \") }\n"
             "Component.onCompleted: { early = sizes(); one.open() }\n"
             "DropdownMenu { id: one\n" + has + " } }";
}

void tst_DropdownMenuDelegate::sizes_data()
{
    QTest::addColumn<QByteArray>("page");
    QTest::addColumn<QByteArray>("view");
    QTest::addColumn<QByteArray>("model");

    // With a width of its own, which is there before the implicit one is known
    const QByteArray has =
            "width: 160; menuHeight: 100\n"
            "DropdownMenuEntry { value: 1; label: \"An entry with a long text\" }\n"
            "DropdownMenuEntry { value: 2; label: \"Two\" }\n";
    const std::pair<const char *, QByteArray> levels[] = {
        { "", "" }, { "Expressive", "Theme.styleVariant: Theme.Material3Expressive\n" }
    };
    const std::pair<const char *, QByteArray> models[] = { { "number", "1" },
                                                           { "array", "[\"a\"]" } };
    for (const auto &[level, theme] : levels) {
        for (const char *view : { "Repeater", "ListView" }) {
            for (const auto &[model, value] : models) {
                QTest::addRow("width%s/%s/%s", level, view, model)
                        << page(theme, has) << QByteArray(view) << value;
            }
        }
    }
}

void tst_DropdownMenuDelegate::sizes()
{
    QFETCH(QByteArray, page);
    QFETCH(QByteArray, view);
    QFETCH(QByteArray, model);
    // Any other message that names a file of the module; Qt's own, as of the fonts, are none
    QTest::failOnWarning(QRegularExpression(QStringLiteral("/Material3/")));

    Pages inside;
    const QString sizes = inside.sizesOf(view + " { width: 300; height: 300; model: " + model
                                         + "\ndelegate: " + page + " }");
    Pages outside;
    const QString expected = outside.sizesOf(page);
    QCOMPARE(outside.warnings(), QStringList());
    // the menu is open, though the page opened it before the DropdownMenu was complete; four of the
    // field and its button, four of each of two entries, whose heights are 48 and more
    const QStringList later = expected.section(QStringLiteral(", later "), 1).split(u' ');
    QVERIFY2(later.size() == 13 && later[0] == QLatin1String("true"), qPrintable(expected));
    QVERIFY2(later[1].toDouble() >= 112 && later[2].toDouble() >= 40, qPrintable(expected));
    QVERIFY2(later[6].toDouble() >= 48 && later[10].toDouble() >= 48, qPrintable(expected));

    QCOMPARE(sizes, expected);
    // also one that leaves the sizes right
    QCOMPARE(inside.warnings(), QStringList());
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_DropdownMenuDelegate test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_dropdownmenudelegate.moc"
