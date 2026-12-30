// SPDX-License-Identifier: BSD-3-Clause
#include <QtCore/QPointer>
#include <QtCore/QRegularExpression>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtTest/QTest>

#include <memory>

// An app that lets the page with the DropdownMenu go as it hears of something: the choice closes
// the page. What the control does after it has told the app finds nothing of the page any more: a
// Loader ends the context at once and deletes the page later, destroy() deletes it later. The same
// where the page stays and the field alone goes with the choice. Any message of QML fails the test.
class tst_DropdownMenuGoes : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void goes_data();
    void goes();

private:
    QQuickView m_view;
    std::unique_ptr<QQuickItem> m_root;
};

void tst_DropdownMenuGoes::initTestCase()
{
    m_view.resize(400, 600);
    m_view.show();
    m_view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&m_view));
}

void tst_DropdownMenuGoes::cleanup()
{
    m_root.reset();
}

void tst_DropdownMenuGoes::goes_data()
{
    QTest::addColumn<QByteArray>("level");
    QTest::addColumn<QByteArray>("way");
    QTest::addColumn<QByteArray>("heardBy");
    QTest::addColumn<QByteArray>("act");
    QTest::addColumn<QByteArray>("closing");
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<bool>("alone");

    // what the app hears, and what the person does
    struct Case
    {
        const char *heardBy;
        const char *act;
        const char *closing;
        const char *platform;
    };
    static constexpr Case cases[] = {
        { "onSelected", "tap", "All", "MacOS" },
        { "onSelected", "tap", "Self", "MacOS" },
        { "onSelected", "tap", "None", "MacOS" },
        { "onSelected", "tap", "All", "IOS" },
        { "onSelected", "return", "All", "MacOS" },
        { "onSelected", "return", "Self", "MacOS" },
        { "onSelected", "return", "None", "MacOS" },
        { "onSelected", "return without an entry", "All", "MacOS" },
        { "onSelected", "return without an entry", "Self", "MacOS" },
        { "onSelected", "return without an entry", "None", "MacOS" },
        { "onTextChanged", "tap", "All", "MacOS" },
        { "onTextChanged", "tap", "Self", "MacOS" },
        { "onTextChanged", "down", "All", "MacOS" },
        { "onTextChanged", "type", "All", "MacOS" },
        { "onTextChanged", "a new initialSelection", "All", "MacOS" },
        { "onIsOpenChanged", "open", "All", "MacOS" },
        { "onIsOpenChanged", "type", "All", "MacOS" },
        { "onIsOpenChanged", "tap", "All", "MacOS" },
        { "onIsOpenChanged", "tap", "Self", "MacOS" },
        { "onIsOpenChanged", "return", "All", "MacOS" },
        { "onIsOpenChanged", "escape", "All", "MacOS" },
        { "onIsOpenChanged", "press the field", "All", "MacOS" },
    };
    for (const char *level : { "Material3", "Material3Expressive" }) {
        for (const char *way : { "loader", "destroy" }) {
            for (const Case &one : cases) {
                for (const bool alone : { false, true }) {
                    if (alone && qstrcmp(one.heardBy, "onSelected") != 0)
                        continue;
                    QTest::addRow("%s%s, %s, %s, %s, %s, %s", alone ? "the field alone, " : "",
                                  one.heardBy, one.act, one.closing, way, one.platform, level)
                            << QByteArray(level) << QByteArray(way) << QByteArray(one.heardBy)
                            << QByteArray(one.act) << QByteArray(one.closing)
                            << QByteArray(one.platform) << alone;
                }
            }
        }
    }
}

static QQuickItem *childNamed(const QQuickItem *parent, const QString &name)
{
    const QList<QQuickItem *> children = parent->childItems();
    for (QQuickItem *child : children) {
        if (child->objectName() == name)
            return child;
        if (QQuickItem *found = childNamed(child, name))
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

static QPoint middleOf(const QQuickItem *item)
{
    return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
}

void tst_DropdownMenuGoes::goes()
{
    QFETCH(const QByteArray, level);
    QFETCH(const QByteArray, way);
    QFETCH(const QByteArray, heardBy);
    QFETCH(const QByteArray, act);
    QFETCH(const QByteArray, closing);
    QFETCH(const QByteArray, platform);
    QFETCH(const bool, alone);

    const QByteArray field =
            "DropdownMenu { objectName: \"menu\"; x: 40; y: 40; width: 200; labelText: \"Color\"\n"
            "  enableFilter: true; closeBehavior: DropdownMenu." + closing + "\n"
            "  " + heardBy + ": root.go()\n"
            "  DropdownMenuEntry { value: 1; label: \"Blue\"; leadingIcon: \"add\" }\n"
            "  DropdownMenuEntry { value: 2; label: \"Black\" }\n"
            "  DropdownMenuEntry { value: 3; label: \"Gray\" } }";
    // what goes
    const QByteArray gone = alone
            ? field
            : "Item { objectName: \"page\"; width: 400; height: 600\n" + field + " }";
    QQmlComponent component(m_view.engine());
    component.setData(
            "import QtQuick\nimport Material3\n"
            "Item { id: root; width: 400; height: 600\n"
            "property bool armed: false; property int heard: 0; property Item made: null\n"
            "property int reached: 0\n"
            "Theme.platform: Theme." + platform + "; Theme.styleVariant: Theme." + level + "\n"
            "function go() {\n"
            "  if (!root.armed || root.heard++ > 0) return\n"
            "  if (loader.active) loader.active = false; else root.made.destroy() }\n"
            "Component { id: page; " + gone + " }\n"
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
    QPointer<QQuickItem> menu = childNamed(m_root.get(), QStringLiteral("menu"));
    QVERIFY(menu);
    QCOMPARE(childNamed(m_root.get(), QStringLiteral("page")) == nullptr, alone);
    // the fonts of the machine are told of with the first text
    QVERIFY(!m_view.grabWindow().isNull());
    QTest::failOnWarning(QRegularExpression(QStringLiteral(".*")));

    const auto isOpen = [&menu] { return menu && menu->property("isOpen").toBool(); };
    const auto arm = [this] { m_root->setProperty("armed", true); };
    const QPoint inField(100, 60);
    const bool opens = act == "open" || (act == "type" && heardBy == "onIsOpenChanged");
    if (act == "type") {
        // the field has the keys and the menu is closed
        auto *input = menu->property("fieldItem").value<QQuickItem *>();
        QVERIFY(input);
        input->forceActiveFocus();
        QVERIFY(!isOpen());
        arm();
        QTest::keyClick(&m_view, Qt::Key_B);
    } else if (act == "a new initialSelection") {
        arm();
        QVERIFY(menu->setProperty("initialSelection", 2));
    } else if (opens) {
        arm();
        QTest::mouseClick(&m_view, Qt::LeftButton, Qt::NoModifier, inField);
    } else {
        QTest::mouseClick(&m_view, Qt::LeftButton, Qt::NoModifier, inField);
        QTRY_VERIFY(isOpen());
        QTest::qWait(level == "Material3" ? 100 : 800); // it has opened
        if (act == "tap") {
            QQuickItem *entry = nullptr;
            QVERIFY(QMetaObject::invokeMethod(menu, "entryAt", Q_RETURN_ARG(QQuickItem *, entry),
                                              Q_ARG(int, 1)));
            QVERIFY(entry);
            arm();
            QTest::mouseClick(&m_view, Qt::LeftButton, Qt::NoModifier, middleOf(entry));
        } else if (act == "press the field") {
            arm();
            QTest::mouseClick(&m_view, Qt::LeftButton, Qt::NoModifier, inField);
        } else if (act == "escape") {
            arm();
            QTest::keyClick(&m_view, Qt::Key_Escape);
        } else if (act == "down") {
            arm();
            QTest::keyClick(&m_view, Qt::Key_Down);
        } else {
            if (act == "return")
                QTest::keyClick(&m_view, Qt::Key_Down);
            arm();
            QTest::keyClick(&m_view, Qt::Key_Return);
        }
    }
    QTRY_VERIFY(m_root->property("heard").toInt() > 0);
    QTRY_VERIFY(!menu);
    // what was to come later: callLater(), the animations, the popup's end
    QTest::qWait(level == "Material3" ? 50 : 400);
    QVERIFY(!m_view.grabWindow().isNull());
    QVERIFY(!hasPopup(m_view.contentItem()));
    // the window goes on, and nothing takes the press from what lies behind
    const int reached = m_root->property("reached").toInt();
    QTest::mouseClick(&m_view, Qt::LeftButton, Qt::NoModifier, inField);
    QCOMPARE(m_root->property("reached").toInt(), reached + 1);
    QTest::keyClick(&m_view, Qt::Key_Return);
}

QTEST_MAIN(tst_DropdownMenuGoes)

#include "tst_dropdownmenugoes.moc"
