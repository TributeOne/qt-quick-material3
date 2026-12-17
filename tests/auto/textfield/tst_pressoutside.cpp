// SPDX-License-Identifier: BSD-3-Clause
#include "textfield/pressoutside.h"

#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QGuiApplication>
#include <QtGui/QMouseEvent>
#include <QtGui/QPointingDevice>
#include <QtGui/QStyleHints>
#include <QtGui/QTabletEvent>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QtCore/QScopeGuard>

#include <memory>
#include <utility>

// A text field gives up the focus when something else is pressed, as the source's does
// (flutter 3.47.9: widgets/editable_text.dart:6880-6910), and takes the press from nobody.
class tst_PressOutside : public QObject
{
    Q_OBJECT

public:
    enum Pointer { Mouse, RightMouse, Finger, Stylus };
    Q_ENUM(Pointer)

private slots:
    void initTestCase();
    void init();
    void cleanup();
    void whoTakesTheFocus_data();
    void whoTakesTheFocus();
    void theButtonHasItsClick_data();
    void theButtonHasItsClick();
    void theClickMayGiveItBack();
    void insideKeepsIt_data();
    void insideKeepsIt();
    void anotherFieldTakesIt_data();
    void anotherFieldTakesIt();
    void aFingerScrolls();
    void tabBeginsAnew_data();
    void tabBeginsAnew();
    void keysReachTheRest_data();
    void keysReachTheRest();
    void keysOfThePage_data();
    void keysOfThePage();
    void popupsOfTheField_data();
    void popupsOfTheField();
    void comboBoxOfTheField();
    void mouseMadeFromATouch();
    void anotherWindow();
    void theKeyboardGoesFirst_data();
    void theKeyboardGoesFirst();
    void canBeTurnedOff();
    void onlyWithTheFocus();
    void handlesOfTheField();

private:
    void load(const QByteArray &body, const QByteArray &platform = "MacOS");
    QQuickItem *find(const char *name) const { return m_root->findChild<QQuickItem *>(QLatin1String(name)); }
    static QPoint middleOf(const QQuickItem *item)
    {
        return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
    }
    void press(Pointer pointer, QPoint at);
    void release(Pointer pointer, QPoint at);
    void tablet(QEvent::Type type, QPoint at);
    // what is queued by the press
    static void settle() { QCoreApplication::processEvents(); }

    std::unique_ptr<QQuickView> m_view;
    QPointingDevice *m_touch = nullptr;
    const QPointingDevice m_pen { QStringLiteral("test stylus"), 77,
                                  QInputDevice::DeviceType::Stylus,
                                  QPointingDevice::PointerType::Pen,
                                  QInputDevice::Capability::Position, 1, 2 };
    QQuickItem *m_root = nullptr;
    QQuickItem *m_field = nullptr;
};

void tst_PressOutside::initTestCase()
{
    m_touch = QTest::createTouchDevice();
}

void tst_PressOutside::init()
{
    m_view = std::make_unique<QQuickView>();
    m_view->resize(360, 480);
    m_view->show();
    m_view->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(m_view.get()));
}

void tst_PressOutside::cleanup()
{
    m_root = m_field = nullptr;
    m_view.reset();
}

void tst_PressOutside::load(const QByteArray &body, const QByteArray &platform)
{
    auto *component = new QQmlComponent(m_view->engine(), m_view.get());
    component->setData("import QtQuick\nimport QtQuick.Templates as T\nimport Material3\n"
                       "Item { width: 360; height: 480; Theme.platform: Theme." + platform + "\n"
                               + body + "\n}",
                       QUrl());
    auto *root = qobject_cast<QQuickItem *>(component->create());
    QVERIFY2(root, qPrintable(component->errorString()));
    m_view->setContent(QUrl(), component, root);
    m_root = root;
    m_field = find("field");
    QVERIFY(m_field);
    m_field->forceActiveFocus();
    QVERIFY(m_field->hasActiveFocus());
}

static const QByteArray fieldQml =
        "TextField { objectName: \"field\"; x: 20; y: 20; width: 280; labelText: \"Name\"\n"
        "helperText: \"Helper\"; suffixIcon: \"search\" }\n";

void tst_PressOutside::tablet(QEvent::Type type, QPoint at)
{
    const bool down = type == QEvent::TabletPress;
    QTabletEvent event(type, &m_pen, at, m_view->mapToGlobal(at), down ? 0.5 : 0, 0, 0, 0, 0, 0, {},
                       Qt::LeftButton, down ? Qt::LeftButton : Qt::NoButton);
    QCoreApplication::sendEvent(m_view.get(), &event);
}

void tst_PressOutside::press(Pointer pointer, QPoint at)
{
    switch (pointer) {
    case Mouse: QTest::mousePress(m_view.get(), Qt::LeftButton, {}, at); break;
    case RightMouse: QTest::mousePress(m_view.get(), Qt::RightButton, {}, at); break;
    case Finger: QTest::touchEvent(m_view.get(), m_touch).press(0, at, m_view.get()); break;
    case Stylus: tablet(QEvent::TabletPress, at); break;
    }
    settle();
}

void tst_PressOutside::release(Pointer pointer, QPoint at)
{
    switch (pointer) {
    case Mouse: QTest::mouseRelease(m_view.get(), Qt::LeftButton, {}, at); break;
    case RightMouse: QTest::mouseRelease(m_view.get(), Qt::RightButton, {}, at); break;
    case Finger: QTest::touchEvent(m_view.get(), m_touch).release(0, at, m_view.get()); break;
    case Stylus: tablet(QEvent::TabletRelease, at); break;
    }
    settle();
}

void tst_PressOutside::whoTakesTheFocus_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<Pointer>("pointer");
    QTest::addColumn<bool>("keeps");

    for (const char *platform : { "MacOS", "Windows", "Linux", "IOS", "Android", "Fuchsia" }) {
        const bool desktop = platform[0] == 'M' || platform[0] == 'W' || platform[0] == 'L';
        QTest::addRow("%s, mouse", platform) << QByteArray(platform) << Mouse << false;
        QTest::addRow("%s, right button", platform) << QByteArray(platform) << RightMouse << false;
        QTest::addRow("%s, stylus", platform) << QByteArray(platform) << Stylus << false;
        QTest::addRow("%s, finger", platform) << QByteArray(platform) << Finger << !desktop;
    }
}

// Where nothing is
void tst_PressOutside::whoTakesTheFocus()
{
    QFETCH(QByteArray, platform);
    QFETCH(Pointer, pointer);
    QFETCH(bool, keeps);
    load(fieldQml, platform);
    if (QTest::currentTestFailed())
        return;
    const QPoint empty(180, 400);
    press(pointer, empty);
    QCOMPARE(m_field->hasActiveFocus(), keeps);
    release(pointer, empty);
    QCOMPARE(m_field->hasActiveFocus(), keeps);
    // the field can have it again
    m_field->forceActiveFocus();
    settle();
    QVERIFY(m_field->hasActiveFocus());
}

void tst_PressOutside::theButtonHasItsClick_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<Pointer>("pointer");
    QTest::addColumn<bool>("keeps");
    QTest::newRow("macos, mouse") << QByteArray("MacOS") << Mouse << false;
    QTest::newRow("windows, finger") << QByteArray("Windows") << Finger << false;
    QTest::newRow("ios, finger") << QByteArray("IOS") << Finger << true;
}

void tst_PressOutside::theButtonHasItsClick()
{
    QFETCH(QByteArray, platform);
    QFETCH(Pointer, pointer);
    QFETCH(bool, keeps);
    load(fieldQml + "FilledButton { objectName: \"button\"; x: 20; y: 200; text: \"Save\" }",
         platform);
    if (QTest::currentTestFailed())
        return;
    auto *button = find("button");
    QSignalSpy pressed(button, SIGNAL(pressed()));
    QSignalSpy clicked(button, SIGNAL(clicked()));
    press(pointer, middleOf(button));
    QCOMPARE(pressed.count(), 1);
    QVERIFY(button->property("pressed").toBool());
    // it is gone before the click, so that the field has told of its end
    QCOMPARE(m_field->hasActiveFocus(), keeps);
    release(pointer, middleOf(button));
    QCOMPARE(clicked.count(), 1);
    // and the button has not got it
    QVERIFY(!button->hasActiveFocus());
}

// The app gives the focus back in the click, as a form does that found an error. With a busy
// event loop the release comes right after the press.
void tst_PressOutside::theClickMayGiveItBack()
{
    load(fieldQml + "FilledButton { objectName: \"button\"; x: 20; y: 200; text: \"Save\"\n"
                    "property bool had: true\n"
                    "onClicked: { had = parent.children[0].activeFocus; parent.children[0].forceActiveFocus() } }",
         "Windows");
    if (QTest::currentTestFailed())
        return;
    auto *button = find("button");
    const QPointF at = middleOf(button);
    const QPointF global = m_view->mapToGlobal(at);
    for (const bool finger : { false, true }) {
        if (finger) {
            QTest::touchEvent(m_view.get(), m_touch, false).press(0, at.toPoint(), m_view.get()).commit(false);
            QTest::touchEvent(m_view.get(), m_touch, false).release(0, at.toPoint(), m_view.get()).commit(false);
        } else {
            QMouseEvent press(QEvent::MouseButtonPress, at, at, global, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            QMouseEvent release(QEvent::MouseButtonRelease, at, at, global, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
            QCoreApplication::sendEvent(m_view.get(), &press);
            QCoreApplication::sendEvent(m_view.get(), &release);
        }
        QVERIFY(!button->property("had").toBool());
        QVERIFY(button->setProperty("had", true));
        settle();
        QVERIFY(m_field->hasActiveFocus());
    }
}

void tst_PressOutside::insideKeepsIt_data()
{
    QTest::addColumn<QString>("part");
    QTest::newRow("the text") << QString();
    QTest::newRow("the icon") << QStringLiteral("suffixIconItem");
    QTest::newRow("the helper text") << QStringLiteral("supportingItem");
    QTest::newRow("the label") << QStringLiteral("labelItem");
}

void tst_PressOutside::insideKeepsIt()
{
    QFETCH(QString, part);
    load(fieldQml);
    if (QTest::currentTestFailed())
        return;
    const auto *item = part.isEmpty() ? m_field
                                      : m_field->property(part.toLatin1()).value<QQuickItem *>();
    QVERIFY(item);
    for (const Pointer pointer : { Mouse, RightMouse, Finger, Stylus }) {
        press(pointer, middleOf(item));
        QVERIFY(m_field->hasActiveFocus());
        release(pointer, middleOf(item));
        QVERIFY(m_field->hasActiveFocus());
    }
}

void tst_PressOutside::anotherFieldTakesIt_data()
{
    QTest::addColumn<QByteArray>("other");
    QTest::newRow("TextField") << QByteArray("TextField { objectName: \"other\"; x: 20; y: 200; width: 280 }");
    QTest::newRow("TextInput") << QByteArray("TextInput { objectName: \"other\"; x: 20; y: 200; width: 280; text: \"text\" }");
}

// Straight from one to the other: nobody is without the focus between them, where the on-screen
// keyboard would go away and come back
void tst_PressOutside::anotherFieldTakesIt()
{
    QFETCH(QByteArray, other);
    load(fieldQml + other);
    if (QTest::currentTestFailed())
        return;
    auto *next = find("other");
    QList<QObject *> focused;
    const auto connection = connect(qGuiApp, &QGuiApplication::focusObjectChanged,
                                    [&focused](QObject *object) { focused << object; });
    const auto guard = qScopeGuard([&connection] { disconnect(connection); });
    press(Mouse, middleOf(next));
    release(Mouse, middleOf(next));
    QVERIFY(next->hasActiveFocus());
    QCOMPARE(focused, QList<QObject *> { next });
}

void tst_PressOutside::aFingerScrolls()
{
    load("Flickable { objectName: \"flick\"; anchors.fill: parent; contentHeight: 1500\n" + fieldQml
                 + "}",
         "IOS");
    if (QTest::currentTestFailed())
        return;
    QPoint at(180, 420);
    press(Finger, at);
    for (int i = 0; i < 12; ++i) {
        QTest::qWait(10); // a Flickable asks the time between the events
        at.ry() -= 4;
        QTest::touchEvent(m_view.get(), m_touch).move(0, at, m_view.get());
    }
    QVERIFY(find("flick")->property("dragging").toBool());
    release(Finger, at);
    QVERIFY(m_field->hasActiveFocus());
}

void tst_PressOutside::tabBeginsAnew_data()
{
    QTest::addColumn<bool>("inScope");
    QTest::newRow("in the window") << false;
    QTest::newRow("in a focus scope") << true;
}

// The focus goes to nobody, and Tab then begins at the first item, as in the source
// (widgets/focus_manager.dart:937-948, widgets/focus_traversal.dart:590-606)
void tst_PressOutside::tabBeginsAnew()
{
    QFETCH(bool, inScope);
    load(QByteArray("FocusScope { objectName: \"scope\"; width: 360; height: 480; focus: ")
         + (inScope ? "true" : "false")
         + "\nFilledButton { objectName: \"first\"; x: 20; y: 200; text: \"First\" }\n" + fieldQml
         + "FilledButton { objectName: \"last\"; x: 20; y: 260; text: \"Last\" } }");
    if (QTest::currentTestFailed())
        return;
    QStyleHints *hints = QGuiApplication::styleHints();
    const Qt::TabFocusBehavior before = hints->tabFocusBehavior();
    const auto restore = qScopeGuard([hints, before] { hints->setTabFocusBehavior(before); });
    hints->setTabFocusBehavior(Qt::TabFocusAllControls);

    press(Mouse, { 180, 420 });
    release(Mouse, { 180, 420 });
    QVERIFY(!m_field->hasActiveFocus());
    QVERIFY(!find("first")->hasActiveFocus());
    QVERIFY(!find("last")->hasActiveFocus());
    QTest::keyClick(m_view.get(), Qt::Key_A);
    QCOMPARE(m_field->property("text").toString(), QString());
    QTest::keyClick(m_view.get(), Qt::Key_Tab);
    QVERIFY(find("first")->hasActiveFocus());
}

void tst_PressOutside::keysReachTheRest_data()
{
    QTest::addColumn<QByteArray>("popup");
    QTest::newRow("Dialog") << QByteArray("Dialog { title: \"Title\"; anchors.centerIn: parent");
    QTest::newRow("BottomSheet") << QByteArray("BottomSheet { ");
}

// The focus is with the popup, and Escape closes it. On a page that is a focus scope it is with
// the page, whose Keys have what is typed; every route of the source is one.
void tst_PressOutside::keysReachTheRest()
{
    QFETCH(QByteArray, popup);
    load("FocusScope { id: page; objectName: \"page\"; anchors.fill: parent; focus: true\n"
         "property int keys: 0\nKeys.onPressed: event => { ++keys; event.accepted = true }\n" + popup + "\nid: popup; objectName: \"popup\"; focus: true\ncontentItem: Item {\n"
           "implicitWidth: 280; implicitHeight: 200\n"
           "TextField { objectName: \"inner\"; width: 280; labelText: \"Name\" }\n"
           "Item { objectName: \"empty\"; y: 120; width: 280; height: 60 } } }\n" + fieldQml + "}");
    if (QTest::currentTestFailed())
        return;
    press(Mouse, { 180, 440 });
    release(Mouse, { 180, 440 });
    QVERIFY(!m_field->hasActiveFocus());
    QTest::keyClick(m_view.get(), Qt::Key_Return);
    QCOMPARE(find("page")->property("keys").toInt(), 1);

    auto *opened = m_root->findChild<QObject *>(QStringLiteral("popup"));
    QVERIFY(opened);
    QVERIFY(QMetaObject::invokeMethod(opened, "open"));
    QTRY_VERIFY(opened->property("opened").toBool());
    const auto *content = opened->property("contentItem").value<QQuickItem *>();
    auto *inner = content->findChild<QQuickItem *>(QStringLiteral("inner"));
    const auto *empty = content->findChild<QQuickItem *>(QStringLiteral("empty"));
    QVERIFY(inner && empty);
    inner->forceActiveFocus();
    press(Mouse, middleOf(empty));
    release(Mouse, middleOf(empty));
    QVERIFY(!inner->hasActiveFocus());
    QVERIFY(opened->property("opened").toBool());
    QVERIFY(opened->property("activeFocus").toBool());
    QTest::keyClick(m_view.get(), Qt::Key_Escape);
    QTRY_VERIFY(!opened->property("visible").toBool());
    QCOMPARE(find("page")->property("keys").toInt(), 1);
}

void tst_PressOutside::keysOfThePage_data()
{
    QTest::addColumn<QByteArray>("page");
    QTest::addColumn<bool>("hears");
    QTest::newRow("Page") << QByteArray("T.Page") << true;
    QTest::newRow("Pane") << QByteArray("T.Pane") << true;
    QTest::newRow("FocusScope") << QByteArray("FocusScope") << true;
    // no focus scope: the focus goes past it to the window
    QTest::newRow("Item") << QByteArray("Item") << false;
}

void tst_PressOutside::keysOfThePage()
{
    QFETCH(QByteArray, page);
    QFETCH(bool, hears);
    load(page + " { objectName: \"page\"; anchors.fill: parent\nproperty int keys: 0\n"
                "Keys.onPressed: event => { ++keys; event.accepted = true }\n" + fieldQml + "}");
    if (QTest::currentTestFailed())
        return;
    // the field does not use Escape, so the page has it
    QTest::keyClick(m_view.get(), Qt::Key_Escape);
    QCOMPARE(find("page")->property("keys").toInt(), 1);
    press(Mouse, { 180, 440 });
    release(Mouse, { 180, 440 });
    QVERIFY(!m_field->hasActiveFocus());
    QTest::keyClick(m_view.get(), Qt::Key_Escape);
    QCOMPARE(find("page")->property("keys").toInt(), hears ? 2 : 1);
}

void tst_PressOutside::popupsOfTheField_data()
{
    QTest::addColumn<bool>("ofTheField");
    QTest::newRow("its own") << true;
    QTest::newRow("another one") << false;
}

// A menu that belongs to the field and leaves it the focus
void tst_PressOutside::popupsOfTheField()
{
    QFETCH(bool, ofTheField);
    load(fieldQml + "T.Popup { objectName: \"popup\"; parent: "
         + (ofTheField ? "field" : "null") + "\nid: popup; focus: false; modal: false; x: 20; y: 200\n"
           "width: 200; height: 100; closePolicy: T.Popup.NoAutoClose\n"
           "contentItem: Item { objectName: \"entry\" } }\n"
           "readonly property Item field: children[0]\n"
           "Component.onCompleted: { if (popup.parent === null) popup.parent = this }");
    if (QTest::currentTestFailed())
        return;
    auto *popup = m_root->findChild<QObject *>(QStringLiteral("popup"));
    QVERIFY(popup);
    QVERIFY(QMetaObject::invokeMethod(popup, "open"));
    QTRY_VERIFY(popup->property("opened").toBool());
    QVERIFY(m_field->hasActiveFocus());
    const auto *entry = popup->property("contentItem").value<QQuickItem *>();
    QVERIFY(entry && entry->window() == m_view.get());
    press(Mouse, middleOf(entry));
    release(Mouse, middleOf(entry));
    QCOMPARE(m_field->hasActiveFocus(), ofTheField);
}

void tst_PressOutside::comboBoxOfTheField()
{
    load("T.ComboBox { id: combo; objectName: \"combo\"; x: 20; y: 20; width: 280; height: 56\n"
         "editable: true; model: [\"One\", \"Two\"]; rightPadding: 48\n"
         "contentItem: TextField { objectName: \"field\" }\n"
         "popup: T.Popup { y: 60; width: 280; height: 100; focus: false\n"
         "closePolicy: T.Popup.NoAutoClose; contentItem: Item {} } }");
    if (QTest::currentTestFailed())
        return;
    auto *combo = find("combo");
    auto *popup = combo->property("popup").value<QObject *>();
    QVERIFY(QMetaObject::invokeMethod(popup, "open"));
    QTRY_VERIFY(popup->property("opened").toBool());
    m_field->forceActiveFocus();
    const auto *list = popup->property("contentItem").value<QQuickItem *>();
    press(Mouse, middleOf(list));
    release(Mouse, middleOf(list));
    QVERIFY(m_field->hasActiveFocus());
    press(Mouse, { 180, 420 });
    release(Mouse, { 180, 420 });
    QVERIFY(!m_field->hasActiveFocus());
    QVERIFY(!combo->hasActiveFocus());
}

// A platform may make a mouse's events from a touch. The touch came by itself, and here it was a
// finger that leaves the focus alone
void tst_PressOutside::mouseMadeFromATouch()
{
    load(fieldQml, "IOS");
    if (QTest::currentTestFailed())
        return;
    const QPointF at(180, 400);
    QMouseEvent made(QEvent::MouseButtonPress, at, at, m_view->mapToGlobal(at), Qt::LeftButton,
                     Qt::LeftButton, Qt::NoModifier, Qt::MouseEventSynthesizedBySystem);
    QCoreApplication::sendEvent(m_view.get(), &made);
    settle();
    QVERIFY(m_field->hasActiveFocus());
    release(Mouse, at.toPoint());
}

// Another window is not the source's one surface (widgets/tap_region.dart)
void tst_PressOutside::anotherWindow()
{
    load(fieldQml);
    if (QTest::currentTestFailed())
        return;
    QQuickWindow other;
    other.resize(200, 200);
    other.show();
    QVERIFY(QTest::qWaitForWindowExposed(&other));
    m_view->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(m_view.get()));
    QVERIFY(m_field->hasActiveFocus());
    QMouseEvent there(QEvent::MouseButtonPress, QPointF(100, 100), other.mapToGlobal(QPointF(100, 100)),
                      Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&other, &there);
    settle();
    QVERIFY(m_field->hasActiveFocus());
}

void tst_PressOutside::theKeyboardGoesFirst_data()
{
    QTest::addColumn<QByteArray>("field");
    QTest::addColumn<QString>("focusAfterwards");
    const QByteArray several = "MultilineTextField { objectName: \"field\"; x: 20; y: 20; width: 280 }";
    QTest::newRow("in a page") << "FocusScope { objectName: \"page\"; anchors.fill: parent\n" + fieldQml + "}"
                               << QStringLiteral("page");
    QTest::newRow("in the window") << fieldQml << QString();
    QTest::newRow("a focus scope itself") << several << QString();
}

// On iOS the keyboard is closed while the field has the focus still. That takes the focus from the
// whole window, and it is afterwards where it would have been.
void tst_PressOutside::theKeyboardGoesFirst()
{
    QFETCH(QByteArray, field);
    QFETCH(QString, focusAfterwards);
    load(field, "IOS");
    if (QTest::currentTestFailed())
        return;

    static QQuickView *view;
    static QQuickItem *hiddenWith;
    view = m_view.get();
    hiddenWith = nullptr;
    const auto closes = std::exchange(Material3::PressOutside::keyboardClosesFirst, [] { return true; });
    // what Qt does when the keyboard of iOS goes (qiostextresponder.mm, resignFirstResponder)
    const auto hide = std::exchange(Material3::PressOutside::hideKeyboard, [] {
        hiddenWith = view->activeFocusItem();
        view->contentItem()->scopedFocusItem()->setFocus(false);
    });
    const auto restore = qScopeGuard([closes, hide] {
        Material3::PressOutside::keyboardClosesFirst = closes;
        Material3::PressOutside::hideKeyboard = hide;
    });

    const QQuickItem *input = m_view->activeFocusItem();
    press(Mouse, { 180, 400 });
    QVERIFY(input);
    QCOMPARE(hiddenWith, input);
    QVERIFY(!m_field->hasFocus());
    QCOMPARE(m_view->activeFocusItem(),
             focusAfterwards.isEmpty() ? m_view->contentItem() : find("page"));
    release(Mouse, { 180, 400 });
}

void tst_PressOutside::canBeTurnedOff()
{
    load(fieldQml);
    if (QTest::currentTestFailed())
        return;
    QVERIFY(m_field->property("releaseFocusOnPressOutside").toBool());
    QVERIFY(m_field->setProperty("releaseFocusOnPressOutside", false));
    press(Mouse, { 180, 400 });
    release(Mouse, { 180, 400 });
    QVERIFY(m_field->hasActiveFocus());
    QVERIFY(m_field->setProperty("releaseFocusOnPressOutside", true));
    press(Mouse, { 180, 400 });
    release(Mouse, { 180, 400 });
    QVERIFY(!m_field->hasActiveFocus());
}

// A field without the focus has nothing that watches
void tst_PressOutside::onlyWithTheFocus()
{
    load(fieldQml);
    if (QTest::currentTestFailed())
        return;
    const auto watchers = [this] {
        int count = 0;
        const auto children = m_field->findChildren<QObject *>();
        for (const QObject *child : children)
            count += child->inherits("Material3::PressOutside");
        return count;
    };
    QCOMPARE(watchers(), 1);
    m_field->setFocus(false);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(watchers(), 0);
}

// A stylus on a handle of the field's selection, which lies in the window's overlay, keeps the
// focus: the source's handles are in the field's TextFieldTapRegion
// (flutter 3.47.9: widgets/text_selection.dart:1803-1806)
void tst_PressOutside::handlesOfTheField()
{
    load("TextField { objectName: \"field\"; x: 20; y: 20; width: 280\n"
         "text: \"alpha beta gamma\"; Theme.selectionControls: Theme.StyleControls }",
         "Android");
    if (QTest::currentTestFailed())
        return;
    // a finger's tap shows the collapsed handle
    const QPoint inside = middleOf(m_field);
    press(Finger, inside);
    release(Finger, inside);
    QTRY_VERIFY(m_field->property("startHandleItem").value<QQuickItem *>());
    auto *handle = m_field->property("startHandleItem").value<QQuickItem *>();
    QVERIFY(m_field->hasActiveFocus());
    press(Stylus, middleOf(handle));
    release(Stylus, middleOf(handle));
    QVERIFY(m_field->hasActiveFocus());
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_PressOutside test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_pressoutside.moc"
