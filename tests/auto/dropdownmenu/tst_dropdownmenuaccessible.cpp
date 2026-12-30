// SPDX-License-Identifier: BSD-3-Clause
#include <QtGui/QAccessible>
#include <QtGui/QAccessibleActionInterface>
#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethodEvent>
#include <QtGui/QPointingDevice>
#include <QtGui/QTabletEvent>
#include <QtGui/private/qguiapplication_p.h>
#include <QtGui/qpa/qplatformtheme.h>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtTest/QTest>

#include <memory>
#include <utility>

// DropdownMenu with what QML cannot send or see: what assistive technology is told, a finger, a
// stylus, a word that is being composed, Escape beside a shortcut, and a key of macOS.
class tst_DropdownMenuAccessible : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void field_data();
    void field();
    void stateOnIos();
    void press();
    void entries();
    void finger();
    void fingerScrolls();
    void heldStylus();
    void composedText();
    void committedAfterEscape();
    void escapeBeforeAShortcut();
    void deleteAtTheButton();

private:
    QQuickItem *load(const QByteArray &platform, const QByteArray &code = {});
    QQuickItem *part(const char *name) const
    {
        return m_menu->property(name).value<QQuickItem *>();
    }
    QQuickItem *entry(int index) const;
    bool isOpen() const { return m_menu->property("isOpen").toBool(); }
    static QPoint middleOf(QQuickItem *item)
    {
        return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
    }

    QQuickView m_view;
    QPointingDevice *m_touch = nullptr;
    std::unique_ptr<QQuickItem> m_root;
    QQuickItem *m_menu = nullptr;
};

void tst_DropdownMenuAccessible::initTestCase()
{
    QAccessible::setActive(true);
    m_touch = QTest::createTouchDevice();
    m_view.resize(400, 600);
    m_view.show();
    m_view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&m_view));
}

void tst_DropdownMenuAccessible::cleanup()
{
    if (m_menu)
        QMetaObject::invokeMethod(m_menu, "close");
    m_menu = nullptr;
    m_root.reset();
}

QQuickItem *tst_DropdownMenuAccessible::load(const QByteArray &platform, const QByteArray &code)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n"
                      "Item { id: root; width: 400; height: 600\n"
                      "property int shortcuts: 0; property var chosen: []\n"
                      "Theme.platform: Theme." + platform + "\n"
                      "Shortcut { sequence: \"Escape\"; onActivated: ++root.shortcuts }\n"
                      "DropdownMenu { objectName: \"menu\"; x: 40; y: 40; labelText: \"Color\"\n"
                      "onSelected: value => root.chosen = root.chosen.concat([value])\n"
                      "DropdownMenuEntry { value: 1; label: \"Blue\" }\n"
                      "DropdownMenuEntry { value: 2; label: \"Black & white\" }\n"
                      "DropdownMenuEntry { value: 3; label: \"Gray\"; enabled: false }\n"
                              + code + "} }",
                      QUrl());
    m_root.reset(qobject_cast<QQuickItem *>(component.create()));
    if (!m_root) {
        qWarning() << component.errorString();
        return nullptr;
    }
    m_root->setParentItem(m_view.contentItem());
    m_menu = m_root->findChild<QQuickItem *>("menu");
    return m_menu;
}

QQuickItem *tst_DropdownMenuAccessible::entry(int index) const
{
    QQuickItem *item = nullptr;
    QMetaObject::invokeMethod(m_menu, "entryAt", Q_RETURN_ARG(QQuickItem *, item),
                              Q_ARG(int, index));
    return item;
}

static QAccessibleInterface *toldOf(QQuickItem *item)
{
    return QAccessible::queryAccessibleInterface(item);
}

// dropdown_menu.dart:1347-1366, 1531-1537; dropdown_menu_test.dart:3699-3754, 4379-4453
void tst_DropdownMenuAccessible::field_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<QByteArray>("code");
    QTest::addColumn<bool>("isButton");
    QTest::newRow("macos") << QByteArray("MacOS") << QByteArray() << false;
    QTest::newRow("android") << QByteArray("Android") << QByteArray() << true;
    QTest::newRow("macos, select only") << QByteArray("MacOS") << QByteArray("selectOnly: true\n")
                                        << true;
}

void tst_DropdownMenuAccessible::field()
{
    QFETCH(const QByteArray, platform);
    QFETCH(const QByteArray, code);
    QFETCH(const bool, isButton);
    QVERIFY(load(platform, code + "initialSelection: 1\n"));
    QAccessibleInterface *told = toldOf(part("fieldItem"));
    QVERIFY(told);
    QCOMPARE(told->role(), isButton ? QAccessible::Button : QAccessible::EditableText);
    QCOMPARE(told->text(QAccessible::Name), isButton ? QString("Color\nBlue") : QString("Color"));
    // the button at the end is a part of a field that is one itself
    int buttons = 0;
    for (int i = 0; i < told->childCount(); ++i)
        buttons += told->child(i)->role() == QAccessible::Button ? 1 : 0;
    QCOMPARE(buttons, isButton ? 0 : 1);
}

void tst_DropdownMenuAccessible::stateOnIos()
{
    QVERIFY(load("IOS", "helperText: \"Help\"\n"));
    QAccessibleInterface *told = toldOf(part("fieldItem"));
    QCOMPARE(told->text(QAccessible::Description), QString("Help\nCollapsed"));
    QMetaObject::invokeMethod(m_menu, "open");
    QCOMPARE(told->text(QAccessible::Description), QString("Help\nExpanded"));
}

void tst_DropdownMenuAccessible::press()
{
    QVERIFY(load("Android"));
    QAccessibleActionInterface *actions = toldOf(part("fieldItem"))->actionInterface();
    QVERIFY(actions);
    actions->doAction(QAccessibleActionInterface::pressAction());
    QVERIFY(isOpen());
    actions->doAction(QAccessibleActionInterface::pressAction());
    QVERIFY(!isOpen());
}

void tst_DropdownMenuAccessible::entries()
{
    QVERIFY(load("Android"));
    QMetaObject::invokeMethod(m_menu, "open");
    QCOMPARE(toldOf(entry(0))->role(), QAccessible::MenuItem);
    QCOMPARE(toldOf(entry(0))->text(QAccessible::Name), QString("Blue"));
    QCOMPARE(toldOf(entry(1))->text(QAccessible::Name), QString("Black & white"));
    QVERIFY(toldOf(entry(2))->state().disabled);
    QVERIFY(!toldOf(entry(0))->state().focused);
}

// A finger opens the menu and chooses; the field gets no focus, so no keyboard comes
void tst_DropdownMenuAccessible::finger()
{
    QVERIFY(load("Android"));
    QQuickItem *field = part("fieldItem");
    const QPoint at = field->mapToScene(QPointF(20, 28)).toPoint();
    QTest::touchEvent(&m_view, m_touch).press(0, at);
    QVERIFY(!isOpen());
    QTest::touchEvent(&m_view, m_touch).release(0, at);
    QVERIFY(isOpen());
    QVERIFY(!field->hasActiveFocus());
    QTRY_VERIFY(m_menu->property("menu").value<QObject *>()->property("opened").toBool());
    const QPoint second = middleOf(entry(1));
    QTest::touchEvent(&m_view, m_touch).press(0, second);
    QTest::touchEvent(&m_view, m_touch).release(0, second);
    QCOMPARE(m_menu->property("text").toString(), QString("Black & white"));
    QVERIFY(!isOpen());
}

// A finger that moves on opens nothing
void tst_DropdownMenuAccessible::fingerScrolls()
{
    QVERIFY(load("Android"));
    const QPoint at = part("fieldItem")->mapToScene(QPointF(20, 28)).toPoint();
    QTest::touchEvent(&m_view, m_touch).press(0, at);
    for (int i = 1; i <= 5; ++i)
        QTest::touchEvent(&m_view, m_touch).move(0, at + QPoint(0, 15 * i));
    QTest::touchEvent(&m_view, m_touch).release(0, at + QPoint(0, 75));
    QVERIFY(!isOpen());
}

// Only a finger's long press is none of the presses that open the menu (flutter 3.47.9:
// widgets/text_selection.dart:3699-3705)
void tst_DropdownMenuAccessible::heldStylus()
{
    QVERIFY(load("Android"));
    const QPoint at = part("fieldItem")->mapToScene(QPointF(20, 28)).toPoint();
    const QPointingDevice pen(QStringLiteral("test stylus"), 77, QInputDevice::DeviceType::Stylus,
                              QPointingDevice::PointerType::Pen, QInputDevice::Capability::Position,
                              1, 2);
    const auto send = [&](QEvent::Type type, bool down) {
        QTabletEvent event(type, &pen, at, m_view.mapToGlobal(at), down ? 0.5 : 0, 0, 0, 0, 0, 0,
                           {}, Qt::LeftButton, down ? Qt::LeftButton : Qt::NoButton);
        QCoreApplication::sendEvent(&m_view, &event);
    };
    send(QEvent::TabletPress, true);
    QTest::qWait(650);
    QVERIFY(!isOpen());
    send(QEvent::TabletRelease, false);
    QVERIFY(isOpen());
}

// The source's text has the composed word in it
void tst_DropdownMenuAccessible::composedText()
{
    QVERIFY(load("MacOS", "enableFilter: true\n"));
    m_menu->forceActiveFocus();
    QInputMethodEvent compose("bla", {});
    QCoreApplication::sendEvent(QGuiApplication::focusObject(), &compose);
    QVERIFY(isOpen());
    QCOMPARE(m_menu->property("menu").value<QObject *>()->property("count").toInt(), 1);
    QCOMPARE(toldOf(entry(0))->text(QAccessible::Name), QString("Black & white"));
    QInputMethodEvent commit;
    commit.setCommitString("bla");
    QCoreApplication::sendEvent(QGuiApplication::focusObject(), &commit);
    QCOMPARE(m_menu->property("text").toString(), QString("bla"));
    QCOMPARE(m_menu->property("menu").value<QObject *>()->property("count").toInt(), 1);
}

// A word that becomes text says nothing new: a menu that was closed meanwhile stays closed (flutter
// 3.47.9: widgets/editable_text.dart:4764-4766)
void tst_DropdownMenuAccessible::committedAfterEscape()
{
    QVERIFY(load("MacOS"));
    m_menu->forceActiveFocus();
    QInputMethodEvent compose("bla", {});
    QCoreApplication::sendEvent(QGuiApplication::focusObject(), &compose);
    QVERIFY(isOpen());
    QMetaObject::invokeMethod(m_menu, "close");
    QInputMethodEvent commit;
    commit.setCommitString("bla");
    QCoreApplication::sendEvent(QGuiApplication::focusObject(), &commit);
    QCOMPARE(m_menu->property("text").toString(), QString("bla"));
    QVERIFY(!isOpen());
    // another word is new
    QInputMethodEvent more;
    more.setCommitString("c");
    QCoreApplication::sendEvent(QGuiApplication::focusObject(), &more);
    QVERIFY(isOpen());
}

void tst_DropdownMenuAccessible::escapeBeforeAShortcut()
{
    QVERIFY(load("MacOS"));
    m_menu->forceActiveFocus();
    QMetaObject::invokeMethod(m_menu, "open");
    QTest::keyClick(&m_view, Qt::Key_Escape);
    QVERIFY(!isOpen());
    QCOMPARE(m_root->property("shortcuts").toInt(), 0);
    QTest::keyClick(&m_view, Qt::Key_Escape);
    QCOMPARE(m_root->property("shortcuts").toInt(), 1);
}

// The platform's theme with the keys of macOS, for as long as it is there (as TouchTheme in
// tests/auto/textfield/touchtheme.h)
struct MacKeys : QPlatformTheme
{
    MacKeys() : platform(std::exchange(QGuiApplicationPrivate::platform_theme, this)) { }
    ~MacKeys() override { QGuiApplicationPrivate::platform_theme = platform; }
    const QPalette *palette(Palette type) const override
    {
        return platform ? platform->palette(type) : QPlatformTheme::palette(type);
    }
    const QFont *font(Font type) const override
    {
        return platform ? platform->font(type) : QPlatformTheme::font(type);
    }
    QVariant themeHint(ThemeHint hint) const override
    {
        if (hint == KeyboardScheme)
            return int(MacKeyboardScheme);
        return platform ? platform->themeHint(hint) : QPlatformTheme::themeHint(hint);
    }
    QPlatformTheme *platform;
};

// Control+D is StandardKey.Delete there (Qt 6.11.3: qplatformtheme.cpp:203), as Ctrl+D is on X11:
// it deletes in the field, and not from the button
void tst_DropdownMenuAccessible::deleteAtTheButton()
{
    QVERIFY(load("MacOS", "initialSelection: 1\n"));
    const MacKeys keys;
    const auto press = [this](const char *at) {
        part(at)->forceActiveFocus();
        QVERIFY(part(at)->hasActiveFocus());
        part("fieldItem")->setProperty("cursorPosition", 0);
        QKeyEvent event(QEvent::KeyPress, Qt::Key_D, Qt::MetaModifier, QString(QChar(4)));
        QCoreApplication::sendEvent(&m_view, &event);
    };
    press("buttonItem");
    QCOMPARE(m_menu->property("text").toString(), QString("Blue"));
    press("fieldItem");
    QCOMPARE(m_menu->property("text").toString(), QString("lue"));
}

QTEST_MAIN(tst_DropdownMenuAccessible)

#include "tst_dropdownmenuaccessible.moc"
