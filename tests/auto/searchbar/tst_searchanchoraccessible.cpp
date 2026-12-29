// SPDX-License-Identifier: BSD-3-Clause
#include <QtCore/QStringList>
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethod>
#include <QtGui/QInputMethodEvent>
#include <QtGui/QPointingDevice>
#include <QtGui/QStyleHints>
#include <QtTest/QTest>
#include <QtCore/QScopeGuard>
#include <QtGui/private/qinputmethod_p.h>
#include <qpa/qplatforminputcontext.h>

#include "../textfield/touchtheme.h"
#include "textfield/composedtext.h"

#include <memory>
#include <utility>

// The search view of a SearchAnchor as assistive technology sees it, in both levels: the field of
// a search, named by its hint and with the focus, a button Back, a button that clears the text
// while there is one, and after them the suggestions; the line below the header is no element. An
// anchor that is no control is a button that opens the view (search_anchor.dart:678-680), one with
// a control in it is nothing by itself. And what is typed with an input method: the word that is
// being composed is a part of the text the suggestions are asked for, in the view, and does not
// open it from the bar; and its keyboard, which may make the window lower without closing a docked
// view. Qt Quick gives an item its role only while accessibility is in use, so this is a program
// of its own.
class tst_SearchAnchorAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void view_data();
    void view();
    void composedWord();
    void composedWordInTheBar();
    void composedWordWhileItOpens_data();
    void composedWordWhileItOpens();
    void arrivingWordOpensTheView();
    void composedWordInATappedBar_data();
    void composedWordInATappedBar();
    void composedWordWhileItCloses_data();
    void composedWordWhileItCloses();
    void plainAnchorIsAButton();
    void keyboardMakesTheWindowLower_data();
    void keyboardMakesTheWindowLower();

private:
    std::unique_ptr<QQuickItem> create(const QByteArray &properties);
    static void collect(QAccessibleInterface *parent, const QQuickItem *in, QStringList *shown);
    QStringList shown(const QQuickItem *in = nullptr) const;

    QQuickView m_view;
};

void tst_SearchAnchorAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_view.resize(640, 600);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

std::unique_ptr<QQuickItem> tst_SearchAnchorAccessible::create(const QByteArray &properties)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n"
                      "Item { width: 640; height: 600; Theme.platform: Theme.MacOS\n"
                      "property alias anchor: anchor; property var asked: []\n"
                      "function open() { anchor.openView() }\n"
                      "SearchAnchor { id: anchor; width: 400; viewHintText: \"Songs\"\n"
                              + properties
                              + "\nsuggestionsBuilder: text => { asked.push(text); return [\"One\"] }\n"
                                "delegate: ListTile { required property string modelData\n"
                                "width: ListView.view.width; title: modelData\n"
                                "onClicked: anchor.closeView(modelData) } } }",
                      QUrl());
    std::unique_ptr<QQuickItem> item(qobject_cast<QQuickItem *>(component.create()));
    if (!item) {
        qWarning() << component.errorString();
        return nullptr;
    }
    item->setParentItem(m_view.contentItem());
    return item;
}

// What is told below `parent`, of the items in `in` alone where one is given
void tst_SearchAnchorAccessible::collect(QAccessibleInterface *parent, const QQuickItem *in,
                                         QStringList *shown)
{
    for (int i = 0; i < parent->childCount(); ++i) {
        QAccessibleInterface *child = parent->child(i);
        if (!child || child->state().invisible)
            continue;
        if (in && !in->isAncestorOf(qobject_cast<QQuickItem *>(child->object()))) {
            collect(child, in, shown);
            continue;
        }
        if (child->role() == QAccessible::Button)
            shown->append(QStringLiteral("Button ") + child->text(QAccessible::Name));
        else if (child->role() == QAccessible::EditableText)
            shown->append(QStringLiteral("Field ") + child->text(QAccessible::Name));
        else if (child->role() == QAccessible::Separator)
            shown->append(QStringLiteral("Separator"));
        else if (child->role() == QAccessible::ListItem)
            shown->append(QStringLiteral("Row ") + child->text(QAccessible::Name));
        collect(child, in, shown);
    }
}

QStringList tst_SearchAnchorAccessible::shown(const QQuickItem *in) const
{
    QStringList shown;
    collect(QAccessible::queryAccessibleInterface(const_cast<QQuickView *>(&m_view)), in,
            &shown);
    return shown;
}

void tst_SearchAnchorAccessible::view_data()
{
    QTest::addColumn<QByteArray>("properties");
    QTest::newRow("docked") << QByteArray();
    QTest::newRow("full screen") << QByteArray("isFullScreen: true");
    QTest::newRow("expressive, docked")
            << QByteArray("Theme.styleVariant: Theme.Material3Expressive");
    QTest::newRow("expressive, full screen")
            << QByteArray("isFullScreen: true; Theme.styleVariant: Theme.Material3Expressive");
}

void tst_SearchAnchorAccessible::view()
{
    QFETCH(QByteArray, properties);
    const std::unique_ptr<QQuickItem> root = create(properties);
    QVERIFY(root);
    auto *anchor = root->property("anchor").value<QQuickItem *>();
    QCOMPARE(shown(), QStringList { QStringLiteral("Field Songs") });
    QVERIFY(QMetaObject::invokeMethod(root.get(), "open"));
    auto *popup = anchor->property("popup").value<QObject *>();
    QTRY_VERIFY(popup->property("opened").toBool());
    auto *header = anchor->property("headerItem").value<QQuickItem *>();
    QAccessibleInterface *field = QAccessible::queryAccessibleInterface(header);
    QVERIFY(field);
    QCOMPARE(field->role(), QAccessible::EditableText);
    QVERIFY(field->state().searchEdit);
    QVERIFY(field->state().focused);
    QCOMPARE(field->text(QAccessible::Name), QStringLiteral("Songs"));
    // The header, then the suggestions, as the original has them, and nothing of the line below the
    // header. A ListTile is a button on iOS alone (ListTile.qml)
    const QQuickItem *view = popup->property("contentItem").value<QQuickItem *>();
    QCOMPARE(shown(view),
             (QStringList { QStringLiteral("Field Songs"), QStringLiteral("Button Back"),
                            QStringLiteral("Row One") }));
    // The bar below the view stays, before or after it, as the page below every popup does
    // (docs/known-differences.md)
    QCOMPARE(shown().count(QStringLiteral("Field Songs")), 2);
    QTest::keyClick(&m_view, Qt::Key_A);
    QVERIFY(shown(view).contains(QStringLiteral("Button Clear text")));
}

void tst_SearchAnchorAccessible::composedWord()
{
    const std::unique_ptr<QQuickItem> root = create({});
    QVERIFY(root);
    auto *anchor = root->property("anchor").value<QQuickItem *>();
    QVERIFY(QMetaObject::invokeMethod(root.get(), "open"));
    QTest::keyClick(&m_view, Qt::Key_A);
    QInputMethodEvent composed(QStringLiteral("ni"), {});
    QCoreApplication::sendEvent(m_view.focusObject(), &composed);
    QCOMPARE(root->property("asked").toStringList(),
             (QStringList { QString(), QStringLiteral("a"), QStringLiteral("ani") }));
    QCOMPARE(anchor->property("text").toString(), QStringLiteral("a"));
    QInputMethodEvent committed;
    committed.setCommitString(QStringLiteral("N"));
    QCoreApplication::sendEvent(m_view.focusObject(), &committed);
    QCOMPARE(anchor->property("text").toString(), QStringLiteral("aN"));
    QCOMPARE(root->property("asked").toStringList().constLast(), QStringLiteral("aN"));
}

void tst_SearchAnchorAccessible::composedWordInTheBar()
{
    const std::unique_ptr<QQuickItem> root = create({});
    QVERIFY(root);
    auto *anchor = root->property("anchor").value<QQuickItem *>();
    anchor->property("barItem").value<QQuickItem *>()->forceActiveFocus();
    QInputMethodEvent composed(QStringLiteral("ni"), {});
    QCoreApplication::sendEvent(m_view.focusObject(), &composed);
    QVERIFY(!anchor->property("isOpen").toBool());
    QInputMethodEvent committed;
    committed.setCommitString(QStringLiteral("N"));
    QCoreApplication::sendEvent(m_view.focusObject(), &committed);
    QVERIFY(anchor->property("isOpen").toBool());
    QCOMPARE(anchor->property("headerItem").value<QQuickItem *>()->property("text").toString(),
             QStringLiteral("N"));
}

void tst_SearchAnchorAccessible::plainAnchorIsAButton()
{
    const std::unique_ptr<QQuickItem> root =
            create("Rectangle { implicitWidth: 60; implicitHeight: 40 }");
    QVERIFY(root);
    auto *anchor = root->property("anchor").value<QQuickItem *>();
    QCOMPARE(shown(), QStringList { QStringLiteral("Button Songs") });
    QAccessibleInterface *button = QAccessible::queryAccessibleInterface(anchor);
    QVERIFY(button && button->actionInterface());
    QVERIFY(button->actionInterface()->actionNames().contains(
            QAccessibleActionInterface::pressAction()));
    anchor->setEnabled(false);
    button->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QVERIFY(!anchor->property("isOpen").toBool());
    anchor->setEnabled(true);
    button->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QVERIFY(anchor->property("isOpen").toBool());
    anchor->setProperty("enableTapHandling", false);
    QVERIFY(!shown().contains(QStringLiteral("Button Songs")));

    const std::unique_ptr<QQuickItem> other = create("FilledButton { text: \"Search\" }");
    QVERIFY(other);
    QVERIFY(shown().contains(QStringLiteral("Button Search")));
    QVERIFY(!shown().contains(QStringLiteral("Button Songs")));
}

namespace {

// An on-screen keyboard that is there when the test says so
class Keyboard : public QPlatformInputContext
{
public:
    Keyboard() { QInputMethodPrivate::get(QGuiApplication::inputMethod())->testContext = this; }
    ~Keyboard() override
    {
        QInputMethodPrivate::get(QGuiApplication::inputMethod())->testContext = nullptr;
    }
    bool isValid() const override { return true; }
    bool isInputPanelVisible() const override { return m_shown; }
    void setShown(bool shown)
    {
        m_shown = shown;
        emitInputPanelVisibleChanged();
    }

private:
    bool m_shown = false;
};

} // namespace

namespace {

// An input method that commits its word when it is asked to, as those of the platforms do
class Composer : public QPlatformInputContext
{
public:
    Composer() { QInputMethodPrivate::get(QGuiApplication::inputMethod())->testContext = this; }
    ~Composer() override
    {
        QInputMethodPrivate::get(QGuiApplication::inputMethod())->testContext = nullptr;
    }
    bool isValid() const override { return true; }
    void compose(const QString &committed, const QString &word)
    {
        m_word = word;
        QInputMethodEvent event(word, {});
        event.setCommitString(committed);
        QCoreApplication::sendEvent(QGuiApplication::focusObject(), &event);
    }
    void commit() override
    {
        if (m_word.isEmpty())
            return;
        QInputMethodEvent event;
        event.setCommitString(m_word);
        // iOS still has it while the field takes it (6.11.3: qiostextresponder.mm:796-806)
        if (!resetsWhenTapped)
            m_word.clear();
        QCoreApplication::sendEvent(QGuiApplication::focusObject(), &event);
        m_word.clear();
    }
    // iOS's plugin empties a word that is tapped (6.11.3: qplatforminputcontext.cpp:107-114,
    // qiostextresponder.mm:466-470), Android's leaves it alone (qandroidinputcontext.cpp:948-956)
    void reset() override
    {
        if (!m_word.isEmpty())
            compose({}, {});
    }
    void invokeAction(QInputMethod::Action action, int cursor) override
    {
        if (resetsWhenTapped)
            QPlatformInputContext::invokeAction(action, cursor);
    }

    bool resetsWhenTapped = false;

private:
    QString m_word;
};

} // namespace

void tst_SearchAnchorAccessible::composedWordWhileItOpens_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<int>("cursor");
    QTest::addColumn<bool>("typed");
    QTest::addColumn<QString>("result");
    QTest::newRow("opened by the app") << QString() << 0 << false << QStringLiteral("nix");
    QTest::newRow("opened by the app, in a text")
            << QStringLiteral("ab") << 1 << false << QStringLiteral("anixb");
    QTest::newRow("opened by the word before") << QString() << 0 << true << QStringLiteral("Onix");
    QTest::newRow("opened by the word before, in a text")
            << QStringLiteral("ab") << 1 << true << QStringLiteral("aOnixb");
}

// The word that is being composed in the bar while the view opens is in the view once
void tst_SearchAnchorAccessible::composedWordWhileItOpens()
{
    QFETCH(QString, text);
    QFETCH(int, cursor);
    QFETCH(bool, typed);
    QFETCH(QString, result);
    Composer composer;
    const std::unique_ptr<QQuickItem> root = create({});
    QVERIFY(root);
    auto *anchor = root->property("anchor").value<QQuickItem *>();
    auto *bar = anchor->property("barItem").value<QQuickItem *>();
    anchor->setProperty("text", text);
    bar->forceActiveFocus();
    bar->setProperty("cursorPosition", cursor);
    if (typed) {
        // one word is done and the next has begun, told in one event
        composer.compose(QStringLiteral("O"), QStringLiteral("ni"));
    } else {
        composer.compose({}, QStringLiteral("ni"));
        QVERIFY(!anchor->property("isOpen").toBool());
        QVERIFY(QMetaObject::invokeMethod(root.get(), "open"));
    }
    QVERIFY(anchor->property("isOpen").toBool());
    auto *header = anchor->property("headerItem").value<QQuickItem *>();
    QCOMPARE(QGuiApplication::focusObject(), header);
    composer.compose(QStringLiteral("x"), {});
    QCOMPARE(header->property("text").toString(), result);
    QCOMPARE(header->property("preeditText").toString(), QString());
    QCOMPARE(header->property("selectedText").toString(), QString());
    QCOMPARE(bar->property("text").toString(), result);
    QCOMPARE(bar->property("preeditText").toString(), QString());
    QCOMPARE(anchor->property("text").toString(), result);
    QCOMPARE(root->property("asked").toStringList().constLast(), result);
}

// The keyboard of iOS confirms a word in the bar, which opens the view: the word is there once, and
// the view goes on behind it
void tst_SearchAnchorAccessible::arrivingWordOpensTheView()
{
    using Material3::ComposedText;
    const auto restore = qScopeGuard([] { ComposedText::tapDropsWord = [] { return false; }; });
    ComposedText::tapDropsWord = [] { return true; };
    Composer composer;
    composer.resetsWhenTapped = true;
    const std::unique_ptr<QQuickItem> root = create("Theme.platform: Theme.IOS");
    QVERIFY(root);
    auto *anchor = root->property("anchor").value<QQuickItem *>();
    auto *bar = anchor->property("barItem").value<QQuickItem *>();
    bar->forceActiveFocus();
    composer.compose({}, QStringLiteral("ni"));
    composer.commit();
    QVERIFY(anchor->property("isOpen").toBool());
    auto *header = anchor->property("headerItem").value<QQuickItem *>();
    QCOMPARE(QGuiApplication::focusObject(), header);
    QCOMPARE(bar->property("text").toString(), QStringLiteral("ni"));
    QCOMPARE(header->property("text").toString(), QStringLiteral("ni"));
    composer.compose(QStringLiteral("x"), {});
    QCOMPARE(header->property("text").toString(), QStringLiteral("nix"));
    QCOMPARE(anchor->property("text").toString(), QStringLiteral("nix"));
}

void tst_SearchAnchorAccessible::composedWordInATappedBar_data()
{
    QTest::addColumn<bool>("ios");
    QTest::newRow("Android") << false;
    QTest::newRow("iOS") << true;
}

// The same where a finger opens the view, on the bar in which the word is being composed. On iOS
// the word becomes text with the tap (composedtext.h), and the bar takes the focus with it.
void tst_SearchAnchorAccessible::composedWordInATappedBar()
{
    QFETCH(bool, ios);
    using Material3::ComposedText;
    const auto restore = qScopeGuard([] { ComposedText::tapDropsWord = [] { return false; }; });
    std::unique_ptr<TouchTheme> theme;
    if (ios) {
        ComposedText::tapDropsWord = [] { return true; };
        theme = std::make_unique<TouchTheme>();
        QVERIFY(QGuiApplication::styleHints()->setFocusOnTouchRelease());
    }
    static QPointingDevice *touch = QTest::createTouchDevice();
    Composer composer;
    composer.resetsWhenTapped = ios;
    const std::unique_ptr<QQuickItem> root =
            create(ios ? "Theme.platform: Theme.IOS" : "Theme.platform: Theme.Android");
    QVERIFY(root);
    auto *anchor = root->property("anchor").value<QQuickItem *>();
    auto *bar = anchor->property("barItem").value<QQuickItem *>();
    bar->forceActiveFocus();
    composer.compose({}, QStringLiteral("ni"));
    QCOMPARE(bar->property("preeditText").toString(), QStringLiteral("ni"));
    QVERIFY(!anchor->property("isOpen").toBool());
    const QPoint at = bar->mapToScene(QPointF(bar->width() - 60, bar->height() / 2)).toPoint();
    QTest::touchEvent(&m_view, touch).press(0, at, &m_view);
    QTest::touchEvent(&m_view, touch).release(0, at, &m_view);
    QTRY_VERIFY(anchor->property("isOpen").toBool());
    auto *header = anchor->property("headerItem").value<QQuickItem *>();
    QCOMPARE(QGuiApplication::focusObject(), header);
    composer.compose(QStringLiteral("x"), {});
    QCOMPARE(header->property("text").toString(), QStringLiteral("nix"));
    QCOMPARE(header->property("preeditText").toString(), QString());
    QCOMPARE(bar->property("text").toString(), QStringLiteral("nix"));
    QCOMPARE(bar->property("preeditText").toString(), QString());
    QCOMPARE(anchor->property("text").toString(), QStringLiteral("nix"));
}

void tst_SearchAnchorAccessible::composedWordWhileItCloses_data()
{
    QTest::addColumn<bool>("open");
    QTest::addColumn<QString>("text");
    QTest::newRow("another text") << true << QStringLiteral("One");
    // a field that is given the text it has does nothing (QQuickTextInput::setText())
    QTest::newRow("the text it has") << true << QStringLiteral("a");
    QTest::newRow("in the bar of a closed view") << false << QStringLiteral("a");
}

// The word that is being composed does not come after the text of closeView()
void tst_SearchAnchorAccessible::composedWordWhileItCloses()
{
    QFETCH(bool, open);
    QFETCH(QString, text);
    Composer composer;
    const std::unique_ptr<QQuickItem> root = create({});
    QVERIFY(root);
    auto *anchor = root->property("anchor").value<QQuickItem *>();
    auto *bar = anchor->property("barItem").value<QQuickItem *>();
    anchor->setProperty("text", QStringLiteral("a"));
    if (open)
        QVERIFY(QMetaObject::invokeMethod(root.get(), "open"));
    else
        bar->forceActiveFocus();
    composer.compose({}, QStringLiteral("ni"));
    QCOMPARE(anchor->property("isOpen").toBool(), open);
    auto *field = open ? anchor->property("headerItem").value<QQuickItem *>() : bar;
    QCOMPARE(field->property("preeditText").toString(), QStringLiteral("ni"));
    QVERIFY(QMetaObject::invokeMethod(anchor, "closeView", Q_ARG(QVariant, text)));
    QCOMPARE(anchor->property("text").toString(), text);
    if (open) {
        auto *popup = anchor->property("popup").value<QObject *>();
        QTRY_VERIFY(!popup->property("visible").toBool());
    } else {
        // the platform ends the word at the latest when the field loses the focus
        root->forceActiveFocus();
    }
    QCOMPARE(anchor->property("text").toString(), text);
    QCOMPARE(bar->property("text").toString(), text);
    QCOMPARE(bar->property("preeditText").toString(), QString());
}

void tst_SearchAnchorAccessible::keyboardMakesTheWindowLower_data()
{
    // On a desktop only the way out may come in either order: a window that becomes lower with
    // no keyboard to be seen has another size
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<bool>("windowFirst");
    QTest::addColumn<bool>("hiddenFirst");
    QTest::newRow("Android, keyboard first") << QByteArray("Android") << false << true;
    QTest::newRow("Android, window first") << QByteArray("Android") << true << false;
    QTest::newRow("iOS, window first") << QByteArray("IOS") << true << true;
    QTest::newRow("Windows, hidden first") << QByteArray("Windows") << false << true;
    QTest::newRow("Windows, window back first") << QByteArray("Windows") << false << false;
}

void tst_SearchAnchorAccessible::keyboardMakesTheWindowLower()
{
    QFETCH(QByteArray, platform);
    QFETCH(bool, windowFirst);
    QFETCH(bool, hiddenFirst);
    Keyboard keyboard;
    const std::unique_ptr<QQuickItem> root =
            create("isFullScreen: false; Theme.platform: Theme." + platform);
    QVERIFY(root);
    auto *anchor = root->property("anchor").value<QQuickItem *>();
    QVERIFY(QMetaObject::invokeMethod(root.get(), "open"));
    const auto setHeight = [this](int height) {
        m_view.resize(640, height);
        return QTest::qWaitFor([this, height] { return m_view.contentItem()->height() == height; });
    };
    if (!windowFirst)
        keyboard.setShown(true);
    QVERIFY(setHeight(360));
    if (windowFirst)
        keyboard.setShown(true);
    QVERIFY(anchor->property("isOpen").toBool());
    if (hiddenFirst)
        keyboard.setShown(false);
    QVERIFY(setHeight(600));
    if (!hiddenFirst)
        keyboard.setShown(false);
    QVERIFY(anchor->property("isOpen").toBool());
    // it is another window
    m_view.resize(700, 600);
    QTRY_VERIFY(!anchor->property("isOpen").toBool());
    m_view.resize(640, 600);
    QTRY_COMPARE(m_view.contentItem()->width(), 640.0);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_SearchAnchorAccessible test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_searchanchoraccessible.moc"
