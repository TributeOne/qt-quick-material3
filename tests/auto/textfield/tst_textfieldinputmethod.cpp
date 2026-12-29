// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethod>
#include <QtGui/QInputMethodEvent>
#include <QtGui/QPointingDevice>
#include <QtGui/QStyleHints>
#include <QtGui/QTextCharFormat>
#include <QtTest/QTest>
#include <QtCore/QMetaEnum>
#include <QtCore/QScopeGuard>
#include <QtGui/private/qinputmethod_p.h>
#include <qpa/qplatforminputcontext.h>
#include <qpa/qwindowsysteminterface.h>

#include "textfield/composedtext.h"
#include "touchtheme.h"

#include <memory>

using Material3::ComposedText;

// TextField and what an input method sends it. An input method event cannot be sent from
// QML, so this is a program of its own.
//
// On iOS, focusing a second field makes the input method reset the first one, and that
// reset reaches the new field before its focus does: an event with an empty preedit text
// and a text format (Qt 6.11.3: qiosinputcontext.mm, setMarkedText: with an empty string).
// Qt's text input clears its layout with the formats, makes the cursor delegate from the
// empty cursor rectangle of the cleared layout and rebuilds the layout without moving the
// delegate (qquicktextinput.cpp:3695-3710, :859-871; qquicktextutil.cpp:15-29). The style's
// cursor follows the field's cursor rectangle itself.
class tst_TextFieldInputMethod : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cursorAfterReset_data();
    void cursorAfterReset();
    void hints_data();
    void hints();
    void passwordOnIos();
    void tappedWord_data();
    void tappedWord();
    void tappedWordOnceWhenTheFocusGoesOn_data();
    void tappedWordOnceWhenTheFocusGoesOn();
    void arrivingWordOnceWhenTheFocusGoesOn_data();
    void arrivingWordOnceWhenTheFocusGoesOn();
    void tappedWordInTheStylesControls();
    void heldWord_data();
    void heldWord();
    void deletedWord_data();
    void deletedWord();
    void canceledTouchLeavesTheWord_data();
    void canceledTouchLeavesTheWord();
    void tappedWordElsewhere_data();
    void tappedWordElsewhere();
    void cleanup();

private:
    std::unique_ptr<QQuickItem> stage(const QByteArray &field, const QByteArray &more = {},
                                      bool holds = true);
    static QPoint placeOf(QQuickItem *root, int position);

    QPointingDevice *m_touch = nullptr;
    QQuickView m_view;
};

// The cursor delegate the field made
static QQuickItem *cursorOf(QQuickItem *field)
{
    const auto children = field->childItems();
    for (QQuickItem *child : children) {
        if (child->property("caretItem").isValid())
            return child;
    }
    return nullptr;
}

void tst_TextFieldInputMethod::initTestCase()
{
#ifndef Q_OS_IOS
    QVERIFY(!ComposedText::tapDropsWord());
#endif
    m_view.resize(320, 240);
    m_view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&m_view));
}

void tst_TextFieldInputMethod::cursorAfterReset_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::addColumn<QString>("text");

    QTest::newRow("ios, empty") << QByteArray("IOS") << QString();
    QTest::newRow("ios, text") << QByteArray("IOS") << QStringLiteral("Jane");
    QTest::newRow("android, empty") << QByteArray("Android") << QString();
}

void tst_TextFieldInputMethod::cursorAfterReset()
{
    QFETCH(QByteArray, platform);
    QFETCH(QString, text);

    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n"
                      "Column { width: 320; Theme.platform: Theme."
                              + platform
                              + "\n"
                                "TextField { objectName: \"first\"; width: 280; labelText: \"First\" }\n"
                                "TextField { objectName: \"second\"; width: 280; labelText: \"Second\" }\n"
                                "}",
                      QUrl());
    std::unique_ptr<QQuickItem> root(qobject_cast<QQuickItem *>(component.create()));
    QVERIFY2(root, qPrintable(component.errorString()));
    root->setParentItem(m_view.contentItem());
    auto *first = root->findChild<QQuickItem *>(QStringLiteral("first"));
    auto *second = root->findChild<QQuickItem *>(QStringLiteral("second"));
    QVERIFY(first);
    QVERIFY(second);
    QVERIFY(second->setProperty("text", text));

    first->forceActiveFocus();
    QVERIFY(first->hasActiveFocus());
    QVERIFY(!cursorOf(second));

    // The reset of the input method, before the focus moves: an empty preedit text with a
    // text format
    QTextCharFormat format;
    format.setFontUnderline(true);
    QInputMethodEvent reset(QString(),
                            { QInputMethodEvent::Attribute(QInputMethodEvent::TextFormat, 0, 0,
                                                           QVariant(format)) });
    QCoreApplication::sendEvent(second, &reset);

    second->forceActiveFocus();
    QVERIFY(second->hasActiveFocus());

    QQuickItem *cursor = cursorOf(second);
    QVERIFY(cursor);
    // Qt places a cursor delegate in the input's own coordinates (qquicktextinput.cpp:
    // 2941-2945); the style's input is the field
    QCOMPARE(cursor->parentItem(), second);
    const QRectF expected = second->property("cursorRectangle").toRectF();
    QVERIFY(expected.isValid());
    QVERIFY(expected.y() > 0);
    QCOMPARE(cursor->x(), expected.x());
    QCOMPARE(cursor->y(), expected.y());
    QCOMPARE(cursor->height(), expected.height());
}

void tst_TextFieldInputMethod::hints_data()
{
    QTest::addColumn<QByteArray>("properties");
    QTest::addColumn<Qt::InputMethodHints>("expected");

    // textCapitalization none, autocorrect and enableSuggestions on (text_field.dart:279,
    // 296, 299)
    QTest::newRow("default") << QByteArray() << Qt::InputMethodHints(Qt::ImhNoAutoUppercase);
    QTest::newRow("sentences")
            << QByteArray("inputMethodHints: Qt.ImhNone") << Qt::InputMethodHints(Qt::ImhNone);
    QTest::newRow("email") << QByteArray("inputMethodHints: Qt.ImhEmailCharactersOnly")
                           << Qt::InputMethodHints(Qt::ImhEmailCharactersOnly);
    // added by Qt
    QTest::newRow("password")
            << QByteArray("echoMode: TextInput.Password")
            << (Qt::ImhNoAutoUppercase | Qt::ImhNoPredictiveText | Qt::ImhSensitiveData);
}

// What a platform's keyboard is told of the field: on iOS it begins with capitals unless
// ImhNoAutoUppercase is there, and corrects and suggests unless ImhNoPredictiveText is (Qt
// 6.11.3: qiostextresponder.mm:375-386)
void tst_TextFieldInputMethod::hints()
{
    QFETCH(QByteArray, properties);
    QFETCH(Qt::InputMethodHints, expected);

    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\nTextField { " + properties + " }",
                      QUrl());
    std::unique_ptr<QQuickItem> field(qobject_cast<QQuickItem *>(component.create()));
    QVERIFY2(field, qPrintable(component.errorString()));
    field->setParentItem(m_view.contentItem());

    QInputMethodQueryEvent query(Qt::ImHints);
    QCoreApplication::sendEvent(field.get(), &query);
    QCOMPARE(Qt::InputMethodHints(query.value(Qt::ImHints).toInt()), expected);
}

// What iOS is told of a password field, as the field asks for it there: the hidden text that
// makes a secure text entry (qiostextresponder.mm:375). It goes and comes with echoMode, and
// Qt says each time that the hints have changed.
void tst_TextFieldInputMethod::passwordOnIos()
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\nTextField {\n"
                      "function asOnIos() { PasswordEntry.watch(this) } }",
                      QUrl());
    std::unique_ptr<QQuickItem> field(qobject_cast<QQuickItem *>(component.create()));
    QVERIFY2(field, qPrintable(component.errorString()));
    field->setParentItem(m_view.contentItem());
    enum { Normal, NoEcho, Password, PasswordEchoOnEdit };
    const auto hints = [&field] {
        QInputMethodQueryEvent query(Qt::ImHints | Qt::ImEnabled | Qt::ImSurroundingText);
        QCoreApplication::sendEvent(field.get(), &query);
        // the rest of the answer stays the input's, which tells the shown text instead of the
        // real one for PasswordEchoOnEdit (qquicktextinput.cpp:2069-2074)
        const QVariant text = field->property(
                field->property("echoMode").toInt() == PasswordEchoOnEdit ? "displayText" : "text");
        if (!query.isAccepted() || !query.value(Qt::ImEnabled).toBool()
            || query.value(Qt::ImSurroundingText) != text) {
            return Qt::InputMethodHints(Qt::ImhNone);
        }
        return Qt::InputMethodHints(query.value(Qt::ImHints).toInt());
    };
    const auto setEchoMode = [&field](int mode) { return field->setProperty("echoMode", mode); };
    const Qt::InputMethodHints secret =
            Qt::ImhNoAutoUppercase | Qt::ImhNoPredictiveText | Qt::ImhSensitiveData;
    QVERIFY(field->setProperty("text", QStringLiteral("abc")));

    // the enumeration is Qt's, and its numbers are counted on
    const QMetaObject *meta = field->metaObject();
    const QMetaEnum modes = meta->property(meta->indexOfProperty("echoMode")).enumerator();
    QCOMPARE(modes.keyToValue("Password"), int(Password));

    QVERIFY(setEchoMode(Password));
    QCOMPARE(hints(), secret); // not on other platforms
    QVERIFY(QMetaObject::invokeMethod(field.get(), "asOnIos"));
    QCOMPARE(hints(), secret | Qt::ImhHiddenText);

    // the eye that shows the password, and hides it again
    QVERIFY(setEchoMode(Normal));
    QCOMPARE(hints(), Qt::InputMethodHints(Qt::ImhNoAutoUppercase));
    QVERIFY(setEchoMode(Password));
    QCOMPARE(hints(), secret | Qt::ImhHiddenText);

    // an app that asks for hidden text itself, which Qt takes away, gets it as well
    QVERIFY(field->setProperty("inputMethodHints", int(Qt::ImhHiddenText | Qt::ImhSensitiveData)));
    QCOMPARE(hints(), secret | Qt::ImhHiddenText);
    QVERIFY(field->setProperty("inputMethodHints", int(Qt::ImhNoAutoUppercase)));

    QVERIFY(setEchoMode(PasswordEchoOnEdit));
    QCOMPARE(hints(), secret);
}

namespace {

// Qt's plugin for iOS as far as a word goes (Qt 6.11.3): commit() has the word until the field has
// taken it (qiostextresponder.mm:796-806), reset() empties it (:466-470), and a tap on the word is
// Qt's default for it, a reset (qplatforminputcontext.cpp:107-114). Android's leaves a tap alone
// (qandroidinputcontext.cpp:948-956).
class Keyboard : public QPlatformInputContext
{
public:
    enum Kind { Ios, Android };
    explicit Keyboard(Kind kind) : m_kind(kind)
    {
        QInputMethodPrivate::get(QGuiApplication::inputMethod())->testContext = this;
    }
    ~Keyboard() override
    {
        QInputMethodPrivate::get(QGuiApplication::inputMethod())->testContext = nullptr;
    }
    bool isValid() const override { return true; }
    void compose(const QString &word)
    {
        m_word = word;
        // the format comes with an empty word too (qiostextresponder.mm:778-792)
        QTextCharFormat format;
        format.setBackground(QColor(206, 221, 238));
        QInputMethodEvent event(word, { { QInputMethodEvent::TextFormat, 0, int(word.size()),
                                          format } });
        QCoreApplication::sendEvent(QGuiApplication::focusObject(), &event);
    }
    void commit() override
    {
        ++asked;
        if (m_word.isEmpty())
            return;
        ++commits;
        const QString word = m_word;
        send(word);
        m_word.clear();
        // UIKit is told only now (:472-476), and gives a field that has not got the word another
        // one: the next field, if it has the focus by then (measured in the simulator of iOS 17.5)
        const QVariant text = QInputMethod::queryFocusObject(Qt::ImSurroundingText, QVariant());
        if (!text.toString().contains(word))
            send(word);
    }
    // The user confirms the word: UIKit knows of it, and has nothing for a field that comes next
    void confirm()
    {
        send(m_word);
        m_word.clear();
    }
    void reset() override
    {
        if (!m_word.isEmpty())
            compose({});
    }
    // The loupe of a long press at a place of the window (qiostextinputoverlay.mm:633-642)
    static void loupe(const QPoint &at)
    {
        if (queryFocusObject(Qt::ImCursorPosition, at)
            != QInputMethod::queryFocusObject(Qt::ImCursorPosition, QVariant()))
            setSelectionOnFocusObject(at, at);
    }
    void invokeAction(QInputMethod::Action action, int cursor) override
    {
        ++clicks;
        if (m_kind == Ios)
            QPlatformInputContext::invokeAction(action, cursor);
    }

    int asked = 0; // commit(), with a word or without
    int commits = 0;
    int clicks = 0;

private:
    static void send(const QString &word)
    {
        QInputMethodEvent event;
        event.setCommitString(word);
        QCoreApplication::sendEvent(QGuiApplication::focusObject(), &event);
    }

    Kind m_kind;
    QString m_word;
};

} // namespace

void tst_TextFieldInputMethod::cleanup()
{
    ComposedText::tapDropsWord = [] { return false; };
}

// A field with "one " and the focus, and its events in `log`. One that `holds` has a handler of
// pressAndHold(), without which Qt takes a long press for a tap.
std::unique_ptr<QQuickItem> tst_TextFieldInputMethod::stage(const QByteArray &field,
                                                            const QByteArray &more, bool holds)
{
    if (!m_touch)
        m_touch = QTest::createTouchDevice();
    m_view.requestActivate();
    if (!QTest::qWaitForWindowActive(&m_view))
        return nullptr;
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport QtQuick.Templates as T\nimport Material3\n"
                      "Item { id: stage; width: 320; height: 240; Theme.platform: Theme.IOS\n"
                      "Theme.selectionControls: Theme.PlatformControls\n"
                      "property Item editor: field.editor ?? field; property string log\n"
                      "property alias field: field; property alias other: other\n"
                      "function placeOf(position) {\n"
                      "const at = stage.editor.positionToRectangle(position);\n"
                      "const input = stage.editor instanceof TextInput ? stage.editor : null;\n"
                      "return at.height > 0 ? stage.editor.mapToItem(null, "
                      "at.x + (input?.leftPadding ?? 0), "
                      "at.y + (input?.topPadding ?? 0) + at.height / 2) : undefined }\n"
                      "Connections { target: stage.editor\n"
                      "function onPressed() { stage.log += \"pressed \" }\n"
                      "function onReleased() { stage.log += \"released \" } }\n"
                      "Connections { target: "
                              + QByteArray(holds ? "stage.editor" : "null")
                              + "\n"
                                "function onPressAndHold() { stage.log += \"held \" } }\n"
                              + field + " { id: field; y: 20; width: 300; text: \"one \"\n" + more
                              + " }\nTextField { id: other; y: 160; width: 300 } }",
                      QUrl());
    std::unique_ptr<QQuickItem> root(qobject_cast<QQuickItem *>(component.create()));
    if (!root) {
        qWarning() << component.errorString();
        return nullptr;
    }
    root->setParentItem(m_view.contentItem());
    auto *editor = root->property("editor").value<QQuickItem *>();
    editor->forceActiveFocus();
    editor->setProperty("cursorPosition", 4);
    return root;
}

// Where a position of the text is in the window, null if it has none: a word that is being composed
// has no positions yet. TextInput gives the place without its paddings, and counts a press with them
// (6.11.3: qquicktextinput.cpp:1377, :1436); TextEdit has them in both.
QPoint tst_TextFieldInputMethod::placeOf(QQuickItem *root, int position)
{
    QVariant place;
    QMetaObject::invokeMethod(root, "placeOf", Q_RETURN_ARG(QVariant, place),
                              Q_ARG(QVariant, position));
    return place.toPointF().toPoint();
}

enum Gesture { Tap, DoubleTap, Hold, HeldSignal, Drag, Click };

void tst_TextFieldInputMethod::tappedWord_data()
{
    QTest::addColumn<QByteArray>("field");
    QTest::addColumn<int>("gesture");
    QTest::addColumn<int>("position"); // in "one two"
    const std::pair<const char *, Gesture> gestures[] = { { "tap", Tap },
                                                          { "double tap", DoubleTap },
                                                          { "long press", Hold },
                                                          { "long press with a handler",
                                                            HeldSignal },
                                                          { "drag", Drag },
                                                          { "mouse", Click } };
    for (const char *field : { "TextField", "MultilineTextField", "SearchBar" }) {
        for (const auto &[name, gesture] : gestures)
            QTest::addRow("%s, %s in the word", field, name)
                    << QByteArray(field) << int(gesture) << 5;
        QTest::addRow("%s, tap behind the word", field) << QByteArray(field) << int(Tap) << 7;
        QTest::addRow("%s, tap in the text before it", field) << QByteArray(field) << int(Tap) << 1;
    }
}

// On iOS a word that is being composed stays when it is tapped, and all else is as with a word
// that is finished: the same field with "one two" says what that is. pressed(), pressAndHold() and
// released() come as often and in the same order, and a finger's cursor is where it is there. After
// a long press that has a handler Qt does not give the field the release
// (qquickpresshandler.cpp:93-96, qquicktextfield.cpp:891-903): that word would still be composed
// without the style.
void tst_TextFieldInputMethod::tappedWord()
{
    QFETCH(QByteArray, field);
    QFETCH(int, gesture);
    QFETCH(int, position);
    ComposedText::tapDropsWord = [] { return true; };
    QStyleHints *hints = QGuiApplication::styleHints();
    const auto restore = qScopeGuard([hints, hold = hints->mousePressAndHoldInterval(),
                                      twice = hints->mouseDoubleClickInterval()] {
        hints->setMousePressAndHoldInterval(hold);
        hints->setMouseDoubleClickInterval(twice);
    });
    hints->setMousePressAndHoldInterval(100);
    hints->setMouseDoubleClickInterval(100);
    QStringList logs;
    QList<int> cursors;
    for (const bool composed : { false, true }) {
        Keyboard keyboard(Keyboard::Ios);
        const std::unique_ptr<QQuickItem> root = stage(field, {}, gesture == HeldSignal);
        QVERIFY(root);
        auto *editor = root->property("editor").value<QQuickItem *>();
        QCOMPARE(QGuiApplication::focusObject(), editor);
        editor->setProperty("text", QStringLiteral("one two"));
        const QPoint at = placeOf(root.get(), position);
        QVERIFY(!at.isNull());
        if (composed) {
            editor->setProperty("text", QStringLiteral("one "));
            editor->setProperty("cursorPosition", 4);
            keyboard.compose(QStringLiteral("two"));
            QCOMPARE(editor->property("text").toString(), QStringLiteral("one "));
            QCOMPARE(editor->property("preeditText").toString(), QStringLiteral("two"));
        } else {
            editor->setProperty("cursorPosition", 7);
        }
        // no double tap with the turn before
        QTest::qWait(150);
        const auto touch = [&] { return QTest::touchEvent(&m_view, m_touch); };
        switch (gesture) {
        case Click:
            QTest::mouseClick(&m_view, Qt::LeftButton, {}, at);
            break;
        case DoubleTap:
            touch().press(0, at);
            touch().release(0, at);
            Q_FALLTHROUGH();
        case Tap:
            touch().press(0, at);
            touch().release(0, at);
            break;
        case Hold:
        case HeldSignal:
            touch().press(0, at);
            QTest::qWait(200);
            QCOMPARE(root->property("log").toString(),
                     QLatin1String(gesture == Hold ? "pressed " : "pressed held "));
            touch().release(0, at);
            break;
        case Drag:
            touch().press(0, at);
            for (int x : { 4, 8, 12, 16 })
                touch().move(0, at + QPoint(x, 0));
            touch().release(0, at + QPoint(16, 0));
            break;
        }
        QCoreApplication::processEvents();
        // "one |" is a word that is lost, "one |two" one that is still being composed
        QCOMPARE(QString(editor->property("text").toString() + QLatin1Char('|')
                         + editor->property("preeditText").toString()),
                 QStringLiteral("one two|"));
        QCOMPARE(keyboard.commits, composed ? 1 : 0);
        logs << root->property("log").toString();
        cursors << editor->property("cursorPosition").toInt();
    }
    QVERIFY(logs.at(0).contains(QStringLiteral("released")));
    QCOMPARE(logs.at(1), logs.at(0));
    // The field gets the press of a mouse with its release too, after the word is committed (6.11.3:
    // qquickpresshandler.cpp:22-24, qquicktextfield.cpp:896-898), and goes to its place
    if (gesture == Tap || gesture == Click)
        QCOMPARE(cursors.at(0), position);
    QCOMPARE(cursors.at(1), cursors.at(0));
}

void tst_TextFieldInputMethod::tappedWordOnceWhenTheFocusGoesOn_data()
{
    QTest::addColumn<QByteArray>("field");
    QTest::addColumn<int>("position");
    QTest::addColumn<bool>("once");
    QTest::newRow("TextField") << QByteArray("TextField") << 5 << true;
    QTest::newRow("SearchBar") << QByteArray("SearchBar") << 5 << true;
    // Qt commits the word itself where the tap is beside it. How often it comes is not asked here.
    QTest::newRow("Qt's own, beside the word") << QByteArray("T.TextField") << 1 << false;
}

// An app that goes on to the next field with the word: Qt has the platform commit once more as the
// focus goes, while iOS still has the word. The field that is tapped has the focus in the end, as
// with Qt's own: on iOS a field takes it with the release (qquicktextinput.cpp:1653).
void tst_TextFieldInputMethod::tappedWordOnceWhenTheFocusGoesOn()
{
    QFETCH(QByteArray, field);
    QFETCH(int, position);
    QFETCH(bool, once);
    ComposedText::tapDropsWord = [] { return true; };
    const TouchTheme theme;
    QStyleHints *hints = QGuiApplication::styleHints();
    QVERIFY(hints->setFocusOnTouchRelease());
    const auto restore = qScopeGuard([hints, twice = hints->mouseDoubleClickInterval()] {
        hints->setMouseDoubleClickInterval(twice);
    });
    hints->setMouseDoubleClickInterval(100);
    // no double tap with the row before
    QTest::qWait(150);
    Keyboard keyboard(Keyboard::Ios);
    const std::unique_ptr<QQuickItem> root =
            stage(field, "height: 56; property int moves: 0\nonTextEdited: if (moves++ === 0) "
                         "other.forceActiveFocus()");
    QVERIFY(root);
    auto *editor = root->property("editor").value<QQuickItem *>();
    editor->setProperty("text", QStringLiteral("one two"));
    const QPoint at = placeOf(root.get(), position);
    QVERIFY(!at.isNull());
    editor->setProperty("text", QStringLiteral("one "));
    editor->setProperty("cursorPosition", 4);
    keyboard.compose(QStringLiteral("two"));
    QTest::touchEvent(&m_view, m_touch).press(0, at);
    QTest::touchEvent(&m_view, m_touch).release(0, at);
    if (once) {
        QCOMPARE(root->property("other").value<QQuickItem *>()->property("text").toString(),
                 QString());
        QCOMPARE(QString(editor->property("text").toString() + QLatin1Char('|')
                         + editor->property("preeditText").toString()),
                 QStringLiteral("one two|"));
    }
    QVERIFY(editor->property("moves").toInt() > 0);
    QCOMPARE(QGuiApplication::focusObject(), editor);
    QCOMPARE(root->property("log").toString(), QStringLiteral("pressed released "));
}

void tst_TextFieldInputMethod::arrivingWordOnceWhenTheFocusGoesOn_data()
{
    QTest::addColumn<QByteArray>("field");
    QTest::addColumn<bool>("control");
    QTest::newRow("TextField") << QByteArray("TextField") << false;
    QTest::newRow("SearchBar") << QByteArray("SearchBar") << false;
    QTest::newRow("TextField, by a control") << QByteArray("TextField") << true;
    QTest::newRow("SearchBar, by a control") << QByteArray("SearchBar") << true;
}

// The user confirms the word, or a control of the style that is pressed commits it, and every word
// moves the focus on: it comes once, not to the next field either, and the focus goes. An app's handler has no count, and a word that comes again and again then never ends.
void tst_TextFieldInputMethod::arrivingWordOnceWhenTheFocusGoesOn()
{
    QFETCH(QByteArray, field);
    QFETCH(bool, control);
    ComposedText::tapDropsWord = [] { return true; };
    Keyboard keyboard(Keyboard::Ios);
    const std::unique_ptr<QQuickItem> root =
            stage(field, "property int moves: 0\nonTextEdited: if (moves++ < 5) "
                         "other.forceActiveFocus()");
    QVERIFY(root);
    auto *editor = root->property("editor").value<QQuickItem *>();
    auto *other = root->property("other").value<QQuickItem *>();
    keyboard.compose(QStringLiteral("two"));
    if (control)
        ComposedText::commit();
    else
        keyboard.confirm();
    QCOMPARE(QString(editor->property("text").toString() + QLatin1Char('|')
                     + editor->property("preeditText").toString()),
             QStringLiteral("one two|"));
    QCOMPARE(editor->property("moves").toInt(), 1);
    QCOMPARE(other->property("text").toString(), QString());
    QCOMPARE(QGuiApplication::focusObject(), other);
    // the same word again is another word
    editor->forceActiveFocus();
    keyboard.compose(QStringLiteral("two"));
    keyboard.confirm();
    QCOMPARE(editor->property("text").toString(), QStringLiteral("one twotwo"));
}

// With the style's handles a tap on iOS goes to the nearer edge of the word (text_selection.dart:
// 2711), as it does in a finished text
void tst_TextFieldInputMethod::tappedWordInTheStylesControls()
{
    ComposedText::tapDropsWord = [] { return true; };
    Keyboard keyboard(Keyboard::Ios);
    const std::unique_ptr<QQuickItem> root =
            stage("TextField", "Theme.selectionControls: Theme.StyleControls");
    QVERIFY(root);
    auto *field = root->property("field").value<QQuickItem *>();
    keyboard.compose(QStringLiteral("two"));
    const QPoint at = field->mapToScene(QPointF(200, 30)).toPoint();
    QTest::touchEvent(&m_view, m_touch).press(0, at);
    QTest::touchEvent(&m_view, m_touch).release(0, at);
    QCoreApplication::processEvents();
    QCOMPARE(field->property("text").toString(), QStringLiteral("one two"));
    QCOMPARE(field->property("cursorPosition").toInt(), 7);
    QCOMPARE(field->property("selectedText").toString(), QString());
}

void tst_TextFieldInputMethod::heldWord_data()
{
    QTest::addColumn<QByteArray>("field");
    for (const char *field : { "TextField", "MultilineTextField", "SearchBar" })
        QTest::newRow(field) << QByteArray(field);
}

// A long press on the word with the loupe of Qt's plugin for iOS, which takes the touch away from
// the field: the word stays, and the cursor is under the finger, as in a finished text
void tst_TextFieldInputMethod::heldWord()
{
    QFETCH(QByteArray, field);
    ComposedText::tapDropsWord = [] { return true; };
    for (const bool composed : { false, true }) {
        Keyboard keyboard(Keyboard::Ios);
        const std::unique_ptr<QQuickItem> root = stage(field);
        QVERIFY(root);
        auto *editor = root->property("editor").value<QQuickItem *>();
        editor->setProperty("text", QStringLiteral("one two"));
        const QPoint in = placeOf(root.get(), 5);
        const QPoint before = placeOf(root.get(), 2);
        QVERIFY(!in.isNull() && !before.isNull());
        if (composed) {
            editor->setProperty("text", QStringLiteral("one "));
            editor->setProperty("cursorPosition", 4);
            keyboard.compose(QStringLiteral("two"));
        } else {
            editor->setProperty("cursorPosition", 7);
        }
        // the window tells the input method where the field is with a frame
        QTRY_COMPARE(QGuiApplication::inputMethod()->inputItemTransform().map(QPointF()),
                     editor->mapToScene(QPointF()));
        QTest::touchEvent(&m_view, m_touch).press(0, in);
        Keyboard::loupe(in);
        QWindowSystemInterface::handleTouchCancelEvent<QWindowSystemInterface::SynchronousDelivery>(
                &m_view, m_touch);
        QCOMPARE(QString(editor->property("text").toString() + QLatin1Char('|')
                         + editor->property("preeditText").toString()),
                 QStringLiteral("one two|"));
        QCOMPARE(editor->property("cursorPosition").toInt(), 5);
        Keyboard::loupe(before);
        QCOMPARE(editor->property("cursorPosition").toInt(), 2);
        QCOMPARE(editor->property("text").toString(), QStringLiteral("one two"));
        QCOMPARE(keyboard.commits, composed ? 1 : 0);
        QCOMPARE(root->property("log").toString(), QStringLiteral("pressed "));
    }
}

void tst_TextFieldInputMethod::deletedWord_data()
{
    heldWord_data();
}

// A word that the user deletes letter by letter goes, though its last event is as empty as the
// loupe's
void tst_TextFieldInputMethod::deletedWord()
{
    QFETCH(QByteArray, field);
    ComposedText::tapDropsWord = [] { return true; };
    Keyboard keyboard(Keyboard::Ios);
    const std::unique_ptr<QQuickItem> root = stage(field);
    QVERIFY(root);
    auto *editor = root->property("editor").value<QQuickItem *>();
    const int asked = keyboard.asked;
    for (const char *word : { "tw", "t", "" }) {
        keyboard.compose(QLatin1String(word));
        QCOMPARE(editor->property("text").toString(), QStringLiteral("one "));
        QCOMPARE(editor->property("preeditText").toString(), QLatin1String(word));
    }
    QCOMPARE(keyboard.asked, asked);
}

void tst_TextFieldInputMethod::canceledTouchLeavesTheWord_data()
{
    QTest::addColumn<QByteArray>("field");
    for (const char *field : { "TextField", "MultilineTextField", "SearchBar" })
        QTest::newRow(field) << QByteArray(field);
}

// A touch that is taken away is no tap: the word is still being composed
void tst_TextFieldInputMethod::canceledTouchLeavesTheWord()
{
    QFETCH(QByteArray, field);
    ComposedText::tapDropsWord = [] { return true; };
    Keyboard keyboard(Keyboard::Ios);
    const std::unique_ptr<QQuickItem> root = stage(field);
    QVERIFY(root);
    auto *editor = root->property("editor").value<QQuickItem *>();
    keyboard.compose(QStringLiteral("two"));
    const QPoint at = editor->mapToScene(QPointF(100, editor->height() / 2)).toPoint();
    QTest::touchEvent(&m_view, m_touch).press(0, at);
    QWindowSystemInterface::handleTouchCancelEvent<QWindowSystemInterface::SynchronousDelivery>(
            &m_view, m_touch);
    QCOMPARE(root->property("log").toString(), QStringLiteral("pressed "));
    QCOMPARE(keyboard.commits, 0);
    QCOMPARE(keyboard.clicks, 0);
    QCOMPARE(editor->property("text").toString(), QStringLiteral("one "));
    QCOMPARE(editor->property("preeditText").toString(), QStringLiteral("two"));
}

void tst_TextFieldInputMethod::tappedWordElsewhere_data()
{
    QTest::addColumn<QByteArray>("field");
    for (const char *field : { "TextField", "MultilineTextField", "SearchBar" })
        QTest::newRow(field) << QByteArray(field);
}

// On the other platforms the style does nothing about it: Android's word is told of the tap and
// goes on being composed, whatever Theme.platform is
void tst_TextFieldInputMethod::tappedWordElsewhere()
{
    QFETCH(QByteArray, field);
    Keyboard keyboard(Keyboard::Android);
    const std::unique_ptr<QQuickItem> root = stage(field);
    QVERIFY(root);
    auto *editor = root->property("editor").value<QQuickItem *>();
    keyboard.compose(QStringLiteral("two"));
    const QPoint at = editor->mapToScene(QPointF(200, editor->height() / 2)).toPoint();
    QTest::touchEvent(&m_view, m_touch).press(0, at);
    QTest::touchEvent(&m_view, m_touch).release(0, at);
    QCoreApplication::processEvents();
    QCOMPARE(keyboard.clicks, 1);
    QCOMPARE(keyboard.commits, 0);
    QCOMPARE(editor->property("text").toString(), QStringLiteral("one "));
    QCOMPARE(editor->property("preeditText").toString(), QStringLiteral("two"));
    QCOMPARE(root->property("log").toString(), QStringLiteral("pressed released "));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_TextFieldInputMethod test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_textfieldinputmethod.moc"
