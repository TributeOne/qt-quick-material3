// SPDX-License-Identifier: BSD-3-Clause
#include <QtGui/QAccessible>
#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethodEvent>
#include <QtGui/QPointingDevice>
#include <QtGui/QStyleHints>
#include <QtQml/QJSValue>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickView>
#include <QtTest/QTest>
#include <QtCore/QPointer>
#include <QtCore/QScopeGuard>

#include "textfield/composedtext.h"

#include <memory>

// Autocomplete with what QML cannot send or see: a word that is being composed, a finger on an
// option, the Tab key under Qt's setting for every control, Escape beside a shortcut and in a
// dialog, the window that loses its activation, and what assistive technology is told.
class tst_AutocompleteField : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void composedText();
    void pressWhileComposing();
    void pressOnAnOwnOption_data();
    void pressOnAnOwnOption();
    void finger();
    void fingerScrolls();
    void pressOutside();
    void tabSkipsTheOptions();
    void optionsTakeNoFocus();
    void escapeBeforeAShortcut();
    void escapeInADialog();
    void returnStaysHere_data();
    void returnStaysHere();
    void returnThatIsHeld();
    void returnThatEndsAComposition();
    void windowGetsSmaller();
    void windowLosesTheFocus();
    void told();
    void highlightIsTold();
    void toldToPress();
    void announced();

private:
    QQuickItem *load(const QByteArray &code);
    QQuickItem *option(int index) const;
    QObject *shown() const { return m_auto->property("optionsItem").value<QObject *>(); }
    QString text() const { return field()->property("text").toString(); }
    QStringList asked() const { return listOf(m_root.get(), "asked").toStringList(); }
    QStringList chosen() const { return listOf(m_root.get(), "chosen").toStringList(); }
    QQuickItem *field() const { return m_auto->property("fieldItem").value<QQuickItem *>(); }
    // A property that holds a JavaScript array
    static QVariant listOf(QObject *object, const char *name)
    {
        const QVariant value = object->property(name);
        return value.canConvert<QJSValue>() ? value.value<QJSValue>().toVariant() : value;
    }
    static QPoint middleOf(QQuickItem *item)
    {
        return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
    }

    QQuickView m_view;
    QPointingDevice *m_touch = nullptr;
    std::unique_ptr<QQuickItem> m_root;
    QQuickItem *m_auto = nullptr;
};

static QString composedWord;

static void compose(const QString &word)
{
    composedWord = word;
    QInputMethodEvent event(word, {});
    QCoreApplication::sendEvent(QGuiApplication::focusObject(), &event);
}

// Stands in for the platform (tests/auto/controls/tst_composedtext.cpp)
static void commitTo(QObject *input)
{
    if (composedWord.isEmpty())
        return;
    QInputMethodEvent event;
    event.setCommitString(composedWord);
    composedWord.clear();
    QCoreApplication::sendEvent(input, &event);
}

static void commit()
{
    commitTo(QGuiApplication::focusObject());
}

// Qt asks the platform for the word when the focus is about to move (Qt 6.11.3:
// qquickdeliveryagent.cpp:458). There is none here, so the word comes with the press, before the item
// under it takes the focus.
class CommitsBeforePress : public QObject
{
public:
    explicit CommitsBeforePress(QQuickItem *field) : m_field(field) { }

    bool eventFilter(QObject *, QEvent *event) override
    {
        if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::TouchBegin)
            commitTo(m_field);
        return false;
    }

private:
    QQuickItem *m_field;
};

void tst_AutocompleteField::initTestCase()
{
    Material3::ComposedText::commitOnPlatform = commit;
    m_touch = QTest::createTouchDevice();
    m_view.resize(400, 600);
    m_view.show();
    m_view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&m_view));
}

void tst_AutocompleteField::cleanup()
{
    composedWord.clear();
    m_root.reset();
}

// An Autocomplete between two fields, 300 wide and at 100 from the top, with more of the root's
QQuickItem *tst_AutocompleteField::load(const QByteArray &code)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport QtQuick.Templates as T\nimport Material3\n"
                      "Item { id: root; width: 400; height: 600\n"
                      "property var asked: []; property var chosen: []; property int escapes: 0\n"
                      "property bool none: false\n"
                      "readonly property var fruits: [\"apple\", \"apricot\", \"banana\", \"cherry\","
                      " \"fig\", \"grape\", \"kiwi\", \"lemon\"]\n"
                      "TextField { objectName: \"before\"; width: 300 }\n"
                      "Autocomplete { id: auto; objectName: \"auto\"; y: 100; width: 300\n"
                      "optionsBuilder: text => { root.asked.push(text);\n"
                      "return root.none ? [] : root.fruits.filter(f => f.includes(text)) }\n"
                      "onSelected: option => root.chosen.push(option) }\n"
                      "TextField { objectName: \"after\"; y: 400; width: 300 }\n"
                              + code + "}",
                      QUrl());
    m_root.reset(qobject_cast<QQuickItem *>(component.create()));
    if (!m_root) {
        qWarning() << component.errorString();
        return nullptr;
    }
    m_root->setParentItem(m_view.contentItem());
    m_auto = m_root->findChild<QQuickItem *>("auto");
    return m_auto;
}

QQuickItem *tst_AutocompleteField::option(int index) const
{
    QQuickItem *item = nullptr;
    QMetaObject::invokeMethod(m_auto, "optionAt", Q_RETURN_ARG(QQuickItem *, item),
                              Q_ARG(int, index));
    return item;
}

// The source's text has the composed word in it; when the word becomes text, nothing is new
void tst_AutocompleteField::composedText()
{
    QVERIFY(load(""));
    m_auto->forceActiveFocus();
    compose("ap");
    QCOMPARE(text(), QString());
    QCOMPARE(asked(), QStringList({ "", "ap" }));
    QCOMPARE(listOf(m_auto, "options").toList().size(), 3);
    commit();
    QCOMPARE(text(), QString("ap"));
    QCOMPARE(asked(), QStringList({ "", "ap" }));
    compose("r");
    QCOMPARE(asked(), QStringList({ "", "ap", "apr" }));
    QVERIFY(option(0));
    QCOMPARE(option(0)->property("text").toString(), QString("apricot"));
    // the word is given up
    compose("");
    QCOMPARE(asked().last(), QString("ap"));
}

void tst_AutocompleteField::pressWhileComposing()
{
    QVERIFY(load(""));
    m_auto->forceActiveFocus();
    compose("ap");
    QVERIFY(option(1));
    QTest::mouseClick(&m_view, Qt::LeftButton, {}, middleOf(option(1)));
    QCOMPARE(chosen(), QStringList("apricot"));
    QCOMPARE(text(), QString("apricot"));
    QCOMPARE(field()->property("preeditText").toString(), QString());
    QCOMPARE(asked(), QStringList({ "", "ap" }));
    QVERIFY(!shown());
    // and nothing comes after
    commit();
    QCOMPARE(text(), QString("apricot"));
}

void tst_AutocompleteField::pressOnAnOwnOption_data()
{
    QTest::addColumn<bool>("touch");
    QTest::addColumn<bool>("later");
    QTest::addColumn<QByteArray>("button");
    QTest::addColumn<QString>("committed");
    for (const bool touch : { false, true }) {
        for (const bool later : { false, true }) {
            // the style's own commits the word itself, before the app hears of the click
            for (const char *button : { "T.Button", "TextButton" }) {
                for (const char *committed : { "ap", "fig" }) {
                    QTest::addRow("%s, %s, %s, puts in %s", touch ? "finger" : "mouse",
                                  later ? "later" : "at once", button, committed)
                            << touch << later << QByteArray(button) << QString(committed);
                }
            }
        }
    }
}

// An app's own options that take the focus with a press, while a word is being composed, as it nearly
// always is on Android: the source leaves the focus and the word alone (raw:658), and what is selected
// replaces both (raw:529-532; flutter: services/text_input.dart:984). Here the word becomes text with
// the press. A keyboard that corrects it puts another one in, which has other options, all of them
// made anew.
void tst_AutocompleteField::pressOnAnOwnOption()
{
    QFETCH(bool, touch);
    QFETCH(bool, later);
    QFETCH(QByteArray, button);
    QFETCH(QString, committed);

    QVERIFY(load("property var waiting: []\n"
                 "function find(text) { return root.fruits.filter(f => f.includes(text)) }\n"
                 "function answer() { const all = root.waiting; root.waiting = [];\n"
                 "for (const one of all) one() }\n"
                 "Component { id: own; Column { Repeater { model: auto.options\n"
                 + button + " { required property string modelData; text: modelData\n"
                 "width: 300; height: 48; focusPolicy: Qt.StrongFocus\n"
                 "onClicked: auto.select(modelData) } } } }\n"
                 "Component.onCompleted: { auto.optionsViewBuilder = own\n"
                 + (later ? "auto.optionsBuilder = text => { root.asked.push(text);\n"
                            "return new Promise(r => root.waiting.push(() => r(root.find(text)))) } }"
                          : "}")));
    const auto answer = [this] {
        QMetaObject::invokeMethod(m_root.get(), "answer");
        QTest::qWait(20);
    };
    const auto options = [this] { return listOf(m_auto, "options").toStringList(); };
    m_auto->forceActiveFocus();
    answer();
    compose("ap");
    answer();
    const QStringList found = { "apple", "apricot", "grape" };
    QCOMPARE(options(), found);
    QVERIFY(shown());
    composedWord = committed;

    QQuickItem *second = nullptr;
    const auto rows = m_auto->property("optionsItem").value<QQuickItem *>()->childItems();
    for (QQuickItem *row : rows) {
        if (row->property("text").toString() == "apricot")
            second = row;
    }
    QVERIFY(second);
    // the column lays its rows out with the next frame
    QTRY_COMPARE(second->y(), 48);
    CommitsBeforePress platform(field());
    second->installEventFilter(&platform);
    const QPoint at = middleOf(second);
    const QStringList before = asked();
    if (touch)
        QTest::touchEvent(&m_view, m_touch).press(0, at, &m_view);
    else
        QTest::mousePress(&m_view, Qt::LeftButton, {}, at);
    QVERIFY(field()->hasActiveFocus());
    QCOMPARE(text(), committed);
    QCOMPARE(field()->property("preeditText").toString(), QString());
    // the same word asks for nothing
    QCOMPARE(asked(), committed == "ap" ? before : before + QStringList(committed));
    answer();
    QVERIFY(shown());
    QCOMPARE(options(), found);
    if (touch)
        QTest::touchEvent(&m_view, m_touch).release(0, at, &m_view);
    else
        QTest::mouseRelease(&m_view, Qt::LeftButton, {}, at);
    answer();
    QCOMPARE(chosen(), QStringList("apricot"));
    QCOMPARE(text(), QString("apricot"));
    QCOMPARE(field()->property("preeditText").toString(), QString());
    QVERIFY(field()->hasActiveFocus());
    QVERIFY(!shown());
    commit();
    QCOMPARE(text(), QString("apricot"));
}

void tst_AutocompleteField::finger()
{
    QVERIFY(load(""));
    m_auto->forceActiveFocus();
    QVERIFY(option(1));
    const QPoint at = middleOf(option(1));
    QTest::touchEvent(&m_view, m_touch).press(0, at, &m_view);
    QVERIFY(field()->hasActiveFocus());
    QVERIFY(shown());
    QTest::touchEvent(&m_view, m_touch).release(0, at, &m_view);
    QCOMPARE(chosen(), QStringList("apricot"));
    QVERIFY(field()->hasActiveFocus());
    QVERIFY(!shown());
}

void tst_AutocompleteField::fingerScrolls()
{
    QVERIFY(load(""));
    m_auto->forceActiveFocus();
    QVERIFY(shown());
    QVERIFY(option(1));
    QTRY_VERIFY(option(1)->height() > 0);
    QVERIFY(option(2));
    QPoint at = middleOf(option(2));
    QVERIFY(option(0));
    const QPointer<QQuickItem> list = option(0)->parentItem()->parentItem();
    QVERIFY(list->property("contentY").isValid());
    QTest::touchEvent(&m_view, m_touch).press(0, at, &m_view);
    for (int i = 0; i < 6; ++i) {
        QTest::qWait(16);
        at.ry() -= 20;
        QTest::touchEvent(&m_view, m_touch).move(0, at, &m_view);
    }
    QTest::touchEvent(&m_view, m_touch).release(0, at, &m_view);
    QVERIFY(list);
    QVERIFY(list->property("contentY").toReal() > 40);
    QCOMPARE(chosen(), QStringList());
    QVERIFY(field()->hasActiveFocus());
    QVERIFY(shown());
}

// A press on the page is one outside the field, which leaves it and takes the options along
void tst_AutocompleteField::pressOutside()
{
    QVERIFY(load(""));
    field()->setProperty("releaseFocusOnPressOutside", true);
    m_auto->forceActiveFocus();
    QVERIFY(shown());
    QTest::mouseClick(&m_view, Qt::LeftButton, {}, QPoint(380, 550));
    QVERIFY(!field()->hasActiveFocus());
    QVERIFY(!shown());
}

// raw:650-658
void tst_AutocompleteField::tabSkipsTheOptions()
{
    QStyleHints *hints = QGuiApplication::styleHints();
    const Qt::TabFocusBehavior before = hints->tabFocusBehavior();
    const auto restore = qScopeGuard([hints, before] { hints->setTabFocusBehavior(before); });
    hints->setTabFocusBehavior(Qt::TabFocusAllControls);

    QVERIFY(load(""));
    m_root->findChild<QQuickItem *>("before")->forceActiveFocus();
    QTest::keyClick(&m_view, Qt::Key_Tab);
    QVERIFY(field()->hasActiveFocus());
    QVERIFY(shown());
    QTest::keyClick(&m_view, Qt::Key_Tab);
    QVERIFY(m_root->findChild<QQuickItem *>("after")->hasActiveFocus());
    QVERIFY(!shown());
    QTest::keyClick(&m_view, Qt::Key_Backtab, Qt::ShiftModifier);
    QVERIFY(field()->hasActiveFocus());
}

// The condition under which an option may do without Qt.TabFocus, unlike every other button of the
// style (tests/auto/controls/tst_focus.cpp): with the list open no way of giving the focus leads to
// an option, and the Tab key goes on from the field as if there were none (raw:650-658)
void tst_AutocompleteField::optionsTakeNoFocus()
{
    QStyleHints *hints = QGuiApplication::styleHints();
    const Qt::TabFocusBehavior before = hints->tabFocusBehavior();
    const auto restore = qScopeGuard([hints, before] { hints->setTabFocusBehavior(before); });
    hints->setTabFocusBehavior(Qt::TabFocusAllControls);

    QVERIFY(load(""));
    m_auto->forceActiveFocus();
    QVERIFY(shown());
    QVERIFY(option(1));
    const QPoint at = middleOf(option(1));

    // a press, given up beside the option, so that the list stays
    QTest::mousePress(&m_view, Qt::LeftButton, {}, at);
    QCOMPARE(m_view.activeFocusItem(), field());
    QVERIFY(shown());
    QVERIFY(option(1));
    QVERIFY(option(1)->property("pressed").toBool());
    QTest::mouseMove(&m_view, QPoint(380, 550));
    QTest::mouseRelease(&m_view, Qt::LeftButton, {}, QPoint(380, 550));
    QCOMPARE(m_view.activeFocusItem(), field());
    QVERIFY(shown());

    QTest::touchEvent(&m_view, m_touch).press(0, at, &m_view);
    QCOMPARE(m_view.activeFocusItem(), field());
    QVERIFY(shown());
    QVERIFY(option(1));
    QTRY_VERIFY(option(1)->property("pressed").toBool());
    QCOMPARE(m_view.activeFocusItem(), field());
    QTest::touchEvent(&m_view, m_touch).move(0, QPoint(380, at.y()), &m_view);
    QTest::touchEvent(&m_view, m_touch).release(0, QPoint(380, at.y()), &m_view);
    QCOMPARE(m_view.activeFocusItem(), field());
    QVERIFY(shown());
    QCOMPARE(chosen(), QStringList());

    // no stop of the Tab key, also where Qt's chain would lead into the list
    QVERIFY(option(0));
    QVERIFY(!option(0)->activeFocusOnTab());
    QTest::keyClick(&m_view, Qt::Key_Tab);
    QCOMPARE(m_view.activeFocusItem(), m_root->findChild<QQuickItem *>("after"));
    QVERIFY(!shown());
    m_auto->forceActiveFocus();
    QVERIFY(shown());
    QTest::keyClick(&m_view, Qt::Key_Backtab, Qt::ShiftModifier);
    QCOMPARE(m_view.activeFocusItem(), m_root->findChild<QQuickItem *>("before"));
    QVERIFY(!shown());
}

void tst_AutocompleteField::escapeBeforeAShortcut()
{
    QVERIFY(load("Shortcut { sequences: [\"Escape\"]; onActivated: root.escapes += 1 }\n"
                 "Shortcut { sequences: [\"Ctrl+Down\"]; onActivated: root.escapes += 10 }"));
    m_auto->forceActiveFocus();
    QTest::keyClick(&m_view, Qt::Key_Down, Qt::ControlModifier);
    QCOMPARE(m_auto->property("highlightedIndex").toInt(), 7);
    QTest::keyClick(&m_view, Qt::Key_Escape);
    QVERIFY(!shown());
    QCOMPARE(m_root->property("escapes").toInt(), 0);
    QTest::keyClick(&m_view, Qt::Key_Escape);
    QCOMPARE(m_root->property("escapes").toInt(), 1);
}

void tst_AutocompleteField::escapeInADialog()
{
    QVERIFY(load("T.Popup { id: box; objectName: \"box\"; parent: root; width: 380; height: 500\n"
                 "modal: true; focus: true; closePolicy: T.Popup.CloseOnEscape\n"
                 "contentItem: Item { Autocomplete { objectName: \"inBox\"; width: 300\n"
                 "optionsBuilder: text => root.fruits } } }\n"
                 "Component.onCompleted: box.open()"));
    auto *box = m_root->findChild<QObject *>("box");
    QTRY_VERIFY(box->property("opened").toBool());
    m_auto = box->property("contentItem").value<QQuickItem *>()->childItems().constFirst();
    m_auto->forceActiveFocus();
    QVERIFY(shown());
    // over the box
    QVERIFY(option(1));
    QTest::mouseClick(&m_view, Qt::LeftButton, {}, middleOf(option(1)));
    QCOMPARE(text(), QString("apricot"));
    QVERIFY(box->property("opened").toBool());
    QTest::keyClick(&m_view, Qt::Key_Backspace);
    QVERIFY(shown());
    QTest::keyClick(&m_view, Qt::Key_Escape);
    QVERIFY(!shown());
    QVERIFY(box->property("opened").toBool());
    QTest::keyClick(&m_view, Qt::Key_Escape);
    QTRY_VERIFY(!box->property("opened").toBool());
}

// The Return key that selects is none for what lies around the field, a form with a button to send
// it say
void tst_AutocompleteField::returnStaysHere_data()
{
    QTest::addColumn<Qt::Key>("key");
    QTest::newRow("Return") << Qt::Key_Return;
    QTest::newRow("Enter") << Qt::Key_Enter;
}

void tst_AutocompleteField::returnStaysHere()
{
    QFETCH(Qt::Key, key);
    QVERIFY(load("Keys.onReturnPressed: root.escapes += 1\nKeys.onEnterPressed: root.escapes += 1"));
    m_auto->forceActiveFocus();
    QTest::keyClick(&m_view, key);
    QCOMPARE(chosen(), QStringList("apple"));
    QCOMPARE(m_root->property("escapes").toInt(), 0);
    // without a list it is the form's
    QTest::keyClick(&m_view, key);
    QCOMPARE(chosen(), QStringList("apple"));
    QCOMPARE(m_root->property("escapes").toInt(), 1);
}

static void pressReturn(QWindow *window, bool again)
{
    QKeyEvent press(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier, "\r", again);
    QCoreApplication::sendEvent(window, &press);
}

// The repeats of the press that selected are nobody's, and none selects
void tst_AutocompleteField::returnThatIsHeld()
{
    QVERIFY(load("Keys.onReturnPressed: root.escapes += 1"));
    m_auto->forceActiveFocus();
    pressReturn(&m_view, false);
    QCOMPARE(chosen(), QStringList("apple"));
    pressReturn(&m_view, true);
    pressReturn(&m_view, true);
    QCOMPARE(m_root->property("escapes").toInt(), 0);
    // a repeat that finds an open list, from a press before it
    QTest::keyClick(&m_view, Qt::Key_Backspace);
    QVERIFY(shown());
    pressReturn(&m_view, true);
    QVERIFY(shown());
    QCOMPARE(chosen(), QStringList("apple"));
    // a new press is one again
    QTest::keyClick(&m_view, Qt::Key_Return);
    QCOMPARE(chosen(), QStringList({ "apple", "apple" }));
}

void tst_AutocompleteField::returnThatEndsAComposition()
{
    QVERIFY(load("Keys.onReturnPressed: root.escapes += 1"));
    m_auto->forceActiveFocus();
    compose("ap");
    QVERIFY(shown());
    QTest::keyClick(&m_view, Qt::Key_Return);
    QCOMPARE(chosen(), QStringList());
    QCOMPARE(text(), QString("ap"));
    QVERIFY(shown());
    QCOMPARE(m_root->property("escapes").toInt(), 0);
    QTest::keyClick(&m_view, Qt::Key_Return);
    QCOMPARE(chosen(), QStringList("apple"));
}

// The list keeps to what the window has below the field
void tst_AutocompleteField::windowGetsSmaller()
{
    QVERIFY(load(""));
    const auto restore = qScopeGuard([this] { m_view.resize(400, 600); });
    m_auto->forceActiveFocus();
    auto *list = qobject_cast<QQuickItem *>(shown());
    QVERIFY(list);
    QCOMPARE(list->height(), 200.0);
    const qreal bottom = m_auto->y() + m_auto->height();
    m_view.resize(400, 250);
    QTRY_COMPARE(list->height(), 250 - bottom);
    QCOMPARE(list->mapToScene(QPointF()).y(), bottom);
}

void tst_AutocompleteField::windowLosesTheFocus()
{
    QVERIFY(load(""));
    m_auto->forceActiveFocus();
    QVERIFY(shown());
    QQuickView other;
    other.resize(100, 100);
    other.show();
    other.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&other));
    QTRY_VERIFY(!shown());
    other.close();
    m_view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&m_view));
    QTRY_VERIFY(field()->hasActiveFocus());
    QVERIFY(shown());
}

static void collect(QAccessibleInterface *interface, QAccessible::Role role,
                    QList<QAccessibleInterface *> &found)
{
    if (!interface)
        return;
    if (interface->role() == role)
        found.append(interface);
    for (int i = 0; i < interface->childCount(); ++i)
        collect(interface->child(i), role, found);
}

static QList<QAccessibleInterface *> toldIn(QWindow *window, QAccessible::Role role)
{
    QList<QAccessibleInterface *> found;
    collect(QAccessible::queryAccessibleInterface(window), role, found);
    return found;
}

// autocomplete.dart:322-324
void tst_AutocompleteField::told()
{
    QAccessible::setActive(true);
    QVERIFY(load(""));
    m_auto->forceActiveFocus();
    QTest::keyClick(&m_view, Qt::Key_Down);
    const auto buttons = toldIn(&m_view, QAccessible::Button);
    QStringList names;
    QStringList selected;
    for (QAccessibleInterface *button : buttons) {
        names << button->text(QAccessible::Name);
        if (button->state().selected)
            selected << names.last();
        QVERIFY(button->state().selectable);
        QVERIFY(!button->state().focused);
    }
    QCOMPARE(names.mid(0, 2), QStringList({ "apple", "apricot" }));
    QCOMPARE(selected, QStringList("apricot"));
    // the name is said once, and no dialog has opened
    QCOMPARE(toldIn(&m_view, QAccessible::StaticText).size(), 0);
    QCOMPARE(toldIn(&m_view, QAccessible::Dialog).size(), 0);
    QCOMPARE(toldIn(&m_view, QAccessible::ToolTip).size(), 0);
    m_root->findChild<QQuickItem *>("after")->forceActiveFocus();
    QCOMPARE(toldIn(&m_view, QAccessible::Button).size(), 0);
}

static QStringList selections;

// The arrow keys move the highlight while the focus stays in the field: the option they leave and the
// one they come to each tell of the change of their state (autocomplete.dart:324)
void tst_AutocompleteField::highlightIsTold()
{
    QAccessible::setActive(true);
    QVERIFY(load(""));
    m_auto->forceActiveFocus();
    for (int i = 0; i < 3; ++i)
        QVERIFY(QAccessible::queryAccessibleInterface(option(i)));
    selections.clear();
    QAccessible::installUpdateHandler([](QAccessibleEvent *event) {
        if (event->type() != QAccessible::StateChanged
            || !static_cast<QAccessibleStateChangeEvent *>(event)->changedStates().selected)
            return;
        const QAccessibleInterface *told = event->accessibleInterface();
        selections << told->text(QAccessible::Name) + (told->state().selected ? " on" : " off");
    });
    const auto restore = qScopeGuard([] { QAccessible::installUpdateHandler(nullptr); });
    QTest::keyClick(&m_view, Qt::Key_Down);
    selections.sort();
    QCOMPARE(selections, QStringList({ "apple off", "apricot on" }));
    selections.clear();
    QTest::keyClick(&m_view, Qt::Key_Down);
    selections.sort();
    QCOMPARE(selections, QStringList({ "apricot off", "banana on" }));
    QVERIFY(field()->hasActiveFocus());
}

void tst_AutocompleteField::toldToPress()
{
    QAccessible::setActive(true);
    QVERIFY(load(""));
    m_auto->forceActiveFocus();
    QVERIFY(option(1));
    auto *told = QAccessible::queryAccessibleInterface(option(1));
    QVERIFY(told);
    told->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(chosen(), QStringList("apricot"));
    QVERIFY(field()->hasActiveFocus());
}

static QStringList announcements;

// raw:446-468, 501-503; flutter: widgets/localizations.dart:299, 302
void tst_AutocompleteField::announced()
{
    QAccessible::setActive(true);
    announcements.clear();
    QAccessible::installUpdateHandler([](QAccessibleEvent *event) {
        if (event->type() != QAccessible::Announcement)
            return;
        const auto *announcement = static_cast<QAccessibleAnnouncementEvent *>(event);
        announcements << announcement->message();
        if (announcement->politeness() != QAccessible::AnnouncementPoliteness::Polite)
            announcements << "not polite";
    });
    const auto restore = qScopeGuard([] { QAccessible::installUpdateHandler(nullptr); });
    QVERIFY(load(""));
    m_auto->forceActiveFocus();
    QCOMPARE(announcements, QStringList("Search results found"));
    QTest::keyClick(&m_view, 'a');
    QCOMPARE(announcements.size(), 1);
    QTest::keyClick(&m_view, 'x');
    QCOMPARE(announcements, QStringList({ "Search results found", "No results found" }));
    QTest::keyClick(&m_view, 'x');
    QCOMPARE(announcements.size(), 2);
    QTest::keyClick(&m_view, Qt::Key_Backspace);
    QTest::keyClick(&m_view, Qt::Key_Backspace);
    QCOMPARE(announcements.last(), QString("Search results found"));
    QCOMPARE(announcements.size(), 3);
}

QTEST_MAIN(tst_AutocompleteField)

#include "tst_autocompletefield.moc"
