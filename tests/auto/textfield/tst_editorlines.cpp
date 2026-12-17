// SPDX-License-Identifier: BSD-3-Clause
#include <QtQuickControls2/QQuickStyle>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickTextDocument>
#include <QtQuick/QQuickView>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlEngine>
#include <QtGui/QClipboard>
#include <QtGui/QFontDatabase>
#include <QtGui/QFontMetricsF>
#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethodEvent>
#include <QtGui/QPointingDevice>
#include <QtGui/QStyleHints>
#include <QtGui/QTextDocument>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <QtCore/QScopeGuard>

#include "textfield/editorlines.h"

#include "clipboardkeeper.h"

#include <cmath>
#include <memory>

// The lines of a MultilineTextField's editor: every one is 24 high with the letters in its
// middle, however it got there, undo and redo know nothing of it, and a press, a drag and the
// queries of an input method find their place also between the letters of two lines. The layout
// alone is tested in tst_linelayout.cpp.
//
// A test that writes the clipboard runs only offscreen, where the clipboard is the process's own
// (Qt 6.11.3: the offscreen platform keeps the default QPlatformClipboard). In a window it is the
// system's, the user's. Should one write it there all the same, the keeper puts back the
// clipboard of the program's start when the test object goes (clipboardkeeper.h).
static bool ownClipboard()
{
    return QGuiApplication::platformName() == QLatin1String("offscreen");
}

static const char notOwnClipboard[] =
        "Writes the clipboard, which is the user's in a window; runs only offscreen.";

class tst_EditorLines : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();
    void places_data();
    void places();
    void setTexts();
    void undoAndRedo();
    void pasteIsOneStep_data();
    void pasteIsOneStep();
    void composing();
    void higherLetters();
    void cursorAfterASetText();
    void pressBetweenTheLines_data();
    void pressBetweenTheLines();
    void pressBeyondTheEnds();
    void dragStraightDown_data();
    void dragStraightDown();
    void doubleClickBetweenTheLines();
    void otherFontSize();
    void composingJapanese_data();
    void composingJapanese();
    void undoOverEverything();
    void roomForTheHandles();
    void queriesOfAnInputMethod();

private:
    void load(const QString &text, const QByteArray &more = {});
    QString text() const { return m_editor->property("text").toString(); }
    int cursor() const { return m_editor->property("cursorPosition").toInt(); }
    bool canUndo() const { return m_editor->property("canUndo").toBool(); }
    bool canRedo() const { return m_editor->property("canRedo").toBool(); }
    QRectF rectangle(int position) const;
    // a point of the editor in the window
    QPoint at(qreal x, qreal y) const { return m_editor->mapToScene(QPointF(x, y)).toPoint(); }
    void compareLines();

    ClipboardKeeper m_clipboard;
    QQuickView m_view;
    QPointingDevice *m_touch = nullptr;
    std::unique_ptr<QQuickItem> m_field;
    QQuickItem *m_editor = nullptr;
    QTextDocument *m_document = nullptr;
};

static constexpr qreal leading = 2.625; // (24 - 14.84375 - 3.90625) / 2

void tst_EditorLines::initTestCase()
{
    QVERIFY(QFontDatabase::addApplicationFont(
                    QFINDTESTDATA("../../../tools/golden/fonts/Roboto-Regular.ttf")) >= 0);
    m_touch = QTest::createTouchDevice();
    m_view.resize(360, 480);
    m_view.show();
    m_view.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&m_view));
}

void tst_EditorLines::init()
{
    if (ownClipboard())
        QGuiApplication::clipboard()->clear();
}

void tst_EditorLines::cleanup()
{
    m_field.reset();
    m_editor = nullptr;
    m_document = nullptr;
}

void tst_EditorLines::load(const QString &text, const QByteArray &more)
{
    QQmlComponent component(m_view.engine());
    component.setData("import QtQuick\nimport Material3\n"
                      "MultilineTextField { x: 20; y: 20; width: 300; Theme.fontFamily: \"Roboto\"\n"
                      "Theme.brightness: Theme.Light; Theme.platform: Theme.MacOS\n"
                              + more + "}",
                      QUrl());
    m_field.reset(qobject_cast<QQuickItem *>(
            component.createWithInitialProperties({ { QStringLiteral("text"), text } })));
    QVERIFY2(m_field, qPrintable(component.errorString()));
    m_field->setParentItem(m_view.contentItem());
    m_editor = m_field->property("editor").value<QQuickItem *>();
    QVERIFY(m_editor);
    m_document = m_editor->property("textDocument").value<QQuickTextDocument *>()->textDocument();
    m_field->forceActiveFocus();
    QVERIFY(m_editor->hasActiveFocus());
}

QRectF tst_EditorLines::rectangle(int position) const
{
    QRectF result;
    QMetaObject::invokeMethod(m_editor, "positionToRectangle", Q_RETURN_ARG(QRectF, result),
                              Q_ARG(int, position));
    return result;
}

// Every position of the text is on a line of 24
void tst_EditorLines::compareLines()
{
    const int lines = m_editor->property("lineCount").toInt();
    QCOMPARE(m_field->property("flickable").value<QQuickItem *>()->property("contentHeight").toReal(),
             lines * 24.0);
    int line = 0;
    qreal last = leading;
    for (int i = 0; i <= text().size(); ++i) {
        const qreal y = rectangle(i).y();
        if (y != last)
            ++line;
        last = y;
        QVERIFY2(std::abs(y - (line * 24 + leading)) < 0.02,
                 qPrintable(QStringLiteral("position %1: %2, line %3").arg(i).arg(y).arg(line)));
    }
    QCOMPARE(line, lines - 1);
}

#define COMPARE_LINES()                                                                       \
    do {                                                                                      \
        compareLines();                                                                       \
        if (QTest::currentTestFailed())                                                       \
            return;                                                                           \
    } while (false)

void tst_EditorLines::places_data()
{
    QTest::addColumn<QString>("family");
    QTest::newRow("Roboto") << QStringLiteral("Roboto");
#ifdef Q_OS_MACOS
    QTest::newRow("system") << QStringLiteral(".AppleSystemUIFont");
    QTest::newRow("with a leading") << QStringLiteral("Helvetica Neue");
#endif
}

// The letters of every line are in its middle, whatever the font's own ascent and leading
void tst_EditorLines::places()
{
    QFETCH(QString, family);
    load(QStringLiteral("Ag\nAg\nAg"), "font: Qt.font({ family: \"" + family.toUtf8() + "\", pixelSize: 16 })");
    QFont font(family);
    font.setPixelSize(16);
    const QFontMetricsF metrics(font);
    const qreal above = (24 - metrics.ascent() - metrics.descent()) / 2;
    for (int line = 0; line < 3; ++line) {
        const qreal y = rectangle(line * 3).y();
        QVERIFY2(std::abs(y - (line * 24 + above)) < 0.04,
                 qPrintable(QStringLiteral("%1, expected %2").arg(y).arg(line * 24 + above)));
    }
}

void tst_EditorLines::setTexts()
{
    load({});
    COMPARE_LINES();
    QVERIFY(!canUndo());
    for (const char *text : { "one", "one\ntwo\n\nfour", "", "a text that is too long for one line of the field",
                              "one\r\ntwo" }) {
        QVERIFY(m_field->setProperty("text", QString::fromLatin1(text)));
        COMPARE_LINES();
        QVERIFY(!canUndo());
        QCOMPARE(this->text(), QString::fromLatin1(text).remove(QLatin1Char('\r')));
    }
    QMetaObject::invokeMethod(m_editor, "insert", Q_ARG(int, 1), Q_ARG(QString, QStringLiteral("x\ny")));
    COMPARE_LINES();
    QMetaObject::invokeMethod(m_editor, "append", Q_ARG(QString, QStringLiteral("z\nz")));
    COMPARE_LINES();
    QMetaObject::invokeMethod(m_editor, "clear");
    COMPARE_LINES();
}

void tst_EditorLines::undoAndRedo()
{
    load(QStringLiteral("one"));
    const auto undo = [this] { QTest::keyClick(&m_view, Qt::Key_Z, Qt::ControlModifier); };
    const auto redo = [this] { QMetaObject::invokeMethod(m_editor, "redo"); };
    QVERIFY(!canUndo());
    QTest::keyClick(&m_view, Qt::Key_Return);
    QCOMPARE(text(), QStringLiteral("one\n"));
    COMPARE_LINES();
    undo();
    QCOMPARE(text(), QStringLiteral("one"));
    QVERIFY(!canUndo());
    COMPARE_LINES();
    redo();
    QCOMPARE(text(), QStringLiteral("one\n"));
    QVERIFY(!canRedo());
    COMPARE_LINES();
    // everything away, and back
    QMetaObject::invokeMethod(m_editor, "selectAll");
    QTest::keyClick(&m_view, Qt::Key_Backspace);
    QCOMPARE(text(), QString());
    COMPARE_LINES();
    undo();
    QCOMPARE(text(), QStringLiteral("one\n"));
    COMPARE_LINES();
    undo();
    QVERIFY(!canUndo());
    redo();
    redo();
    QVERIFY(!canRedo());
    QCOMPARE(text(), QString());
}

void tst_EditorLines::pasteIsOneStep_data()
{
    QTest::addColumn<QString>("before");
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("to");
    QTest::newRow("into nothing") << QString() << 0 << 0;
    QTest::newRow("in a line") << QStringLiteral("one\ntwo") << 2 << 2;
    QTest::newRow("at the end") << QStringLiteral("one\ntwo") << 7 << 7;
    QTest::newRow("over lines") << QStringLiteral("one\ntwo\nthree") << 1 << 10;
    QTest::newRow("over everything") << QStringLiteral("one\ntwo") << 0 << 7;
}

void tst_EditorLines::pasteIsOneStep()
{
    if (!ownClipboard())
        QSKIP(notOwnClipboard);
    QFETCH(QString, before);
    QFETCH(int, from);
    QFETCH(int, to);
    load(before);
    QGuiApplication::clipboard()->setText(QStringLiteral("A\nB\n\nC"));
    QMetaObject::invokeMethod(m_editor, "select", Q_ARG(int, from), Q_ARG(int, to));
    QTest::keyClick(&m_view, Qt::Key_V, Qt::ControlModifier);
    const QString after = QString(before).replace(from, to - from, QStringLiteral("A\nB\n\nC"));
    QCOMPARE(text(), after);
    QCOMPARE(cursor(), from + 6);
    COMPARE_LINES();
    QVERIFY(canUndo());
    for (int i = 0; i < 2; ++i) {
        QMetaObject::invokeMethod(m_editor, "undo");
        QCOMPARE(text(), before);
        QVERIFY(!canUndo());
        COMPARE_LINES();
        QMetaObject::invokeMethod(m_editor, "redo");
        QCOMPARE(text(), after);
        QVERIFY(!canRedo());
        COMPARE_LINES();
    }
}

// A word that is still being composed is on its line, and so is the cursor in it
void tst_EditorLines::composing()
{
    load(QStringLiteral("one\ntwo "));
    QInputMethodEvent compose(QStringLiteral("hello"),
                              { { QInputMethodEvent::Cursor, 5, 1, {} } });
    QCoreApplication::sendEvent(m_editor, &compose);
    QCOMPARE(m_editor->property("preeditText").toString(), QStringLiteral("hello"));
    QCOMPARE(text(), QStringLiteral("one\ntwo "));
    QCOMPARE(m_editor->property("contentHeight").toReal(), 48.0);
    const QRectF cursor = m_editor->property("cursorRectangle").toRectF();
    QVERIFY(std::abs(cursor.y() - (24 + leading)) < 0.02);
    QVERIFY(cursor.x() > rectangle(7).x() + 10);
    QInputMethodEvent commit;
    commit.setCommitString(QStringLiteral("hello\nyou"));
    QCoreApplication::sendEvent(m_editor, &commit);
    QCOMPARE(text(), QStringLiteral("one\ntwo hello\nyou"));
    COMPARE_LINES();
    QMetaObject::invokeMethod(m_editor, "undo");
    QCOMPARE(text(), QStringLiteral("one\ntwo "));
    QVERIFY(!canUndo());
    COMPARE_LINES();
}

// Letters of another, higher font do not move the lines
void tst_EditorLines::higherLetters()
{
    load(QString::fromUtf8("Ag\nAg नमस्ते ไทย\nAg"));
    QCOMPARE(m_editor->property("contentHeight").toReal(), 72.0);
    QVERIFY(std::abs(rectangle(0).y() - leading) < 0.02);
    QVERIFY(std::abs(rectangle(text().size()).y() - (48 + leading)) < 0.02);
}

// At the end, as in a TextInput; no move of the user's is told
void tst_EditorLines::cursorAfterASetText()
{
    load(QStringLiteral("one\ntwo"));
    QCOMPARE(cursor(), 7);
    auto *lines = m_field->findChild<Material3::EditorLines *>();
    QVERIFY(lines);
    QSignalSpy moved(lines, &Material3::EditorLines::cursorMoved);
    QVERIFY(m_editor->setProperty("cursorPosition", 2));
    QCOMPARE(moved.count(), 1);
    QVERIFY(m_field->setProperty("text", QStringLiteral("another\ntext")));
    QCOMPARE(cursor(), 12);
    QCOMPARE(moved.count(), 1);
    QTest::keyClick(&m_view, Qt::Key_Left);
    QCOMPARE(cursor(), 11);
    QCOMPARE(moved.count(), 2);
    QTest::keyClick(&m_view, Qt::Key_Right);
    QCOMPARE(moved.count(), 3);
    // an app puts it elsewhere
    QVERIFY(m_editor->setProperty("cursorPosition", 0));
    QCOMPARE(cursor(), 0);
}

void tst_EditorLines::pressBetweenTheLines_data()
{
    QTest::addColumn<bool>("finger");
    QTest::newRow("mouse") << false;
    QTest::newRow("finger") << true;
}

// Skia's ParagraphImpl.cpp, getGlyphPositionAtCoordinate(): the line by y, and the place in it
// by x. In a text of three lines, the second and the third of one paragraph.
void tst_EditorLines::pressBetweenTheLines()
{
    QFETCH(bool, finger);
    load(QStringLiteral("first line\nsecond one that is too long for the field"));
    QCOMPARE(m_editor->property("lineCount").toInt(), 3);
    // the begin of each line, and what is 4 letters behind it
    QList<int> begins = { 0, 11, 0 };
    for (int i = 11; i < text().size(); ++i) {
        if (rectangle(i).y() > 48) {
            begins[2] = i;
            break;
        }
    }
    QVERIFY(begins[2] > 0);
    QStyleHints *hints = QGuiApplication::styleHints();
    const int interval = hints->mouseDoubleClickInterval();
    const auto restore = qScopeGuard([=] { hints->setMouseDoubleClickInterval(interval); });
    hints->setMouseDoubleClickInterval(1);
    for (int y = 0; y < 72; ++y) {
        const int expected = begins[y / 24] + 4;
        const QPoint point = at(rectangle(expected).x(), y);
        // elsewhere before
        QVERIFY(m_editor->setProperty("cursorPosition", y < 24 ? 20 : 1));
        if (finger) {
            // two taps in a row are a double tap, which moves no cursor (as in Qt's TextEdit)
            QTest::qWait(2);
            QTest::touchEvent(&m_view, m_touch).press(0, point, &m_view);
            QTest::touchEvent(&m_view, m_touch).release(0, point, &m_view);
        } else {
            QTest::mouseClick(&m_view, Qt::LeftButton, {}, point);
        }
        QVERIFY2(cursor() == expected,
                 qPrintable(QStringLiteral("y %1: %2, expected %3").arg(y).arg(cursor()).arg(expected)));
    }
}

// The editor is as high as its Flickable: here higher than the text
void tst_EditorLines::pressBeyondTheEnds()
{
    load(QStringLiteral("first\nsecond"), "minLines: 4");
    QCOMPARE(m_editor->height(), 96.0);
    QTest::mouseClick(&m_view, Qt::LeftButton, {}, at(rectangle(8).x(), 90));
    QCOMPARE(cursor(), 8);
}

void tst_EditorLines::dragStraightDown_data()
{
    QTest::addColumn<qreal>("from");
    QTest::addColumn<qreal>("to");
    QTest::newRow("down") << 12.0 << 60.0;
    QTest::newRow("up") << 60.0 << 12.0;
    QTest::newRow("from between two lines") << 25.0 << 60.0;
    QTest::newRow("to between two lines") << 12.0 << 49.0;
}

// With the pointer never going sideways. All lines are the same, so the ends are letters of the
// same place.
void tst_EditorLines::dragStraightDown()
{
    QFETCH(qreal, from);
    QFETCH(qreal, to);
    load(QStringLiteral("same line\nsame line\nsame line"));
    const qreal x = rectangle(2).x();
    QTest::mousePress(&m_view, Qt::LeftButton, {}, at(x, from));
    for (int i = 1; i <= 6; ++i)
        QTest::mouseMove(&m_view, at(x, from + (to - from) * i / 6));
    QCOMPARE(cursor(), int(to / 24) * 10 + 2);
    const int first = int(std::min(from, to) / 24) * 10 + 2;
    const int last = int(std::max(from, to) / 24) * 10 + 2;
    QCOMPARE(m_editor->property("selectionStart").toInt(), first);
    QCOMPARE(m_editor->property("selectionEnd").toInt(), last);
    QTest::mouseRelease(&m_view, Qt::LeftButton, {}, at(x, to));
    QCOMPARE(m_editor->property("selectionStart").toInt(), first);
    QCOMPARE(m_editor->property("selectionEnd").toInt(), last);
}

void tst_EditorLines::doubleClickBetweenTheLines()
{
    load(QStringLiteral("first\nthe second line"));
    QTest::mouseDClick(&m_view, Qt::LeftButton, {}, at(rectangle(12).x(), 24.5));
    QCOMPARE(m_editor->property("selectedText").toString(), QStringLiteral("second"));
}

// Other lines at once, and the steps of undo stay
void tst_EditorLines::otherFontSize()
{
    load(QStringLiteral("one"));
    QTest::keyClick(&m_view, Qt::Key_Return);
    QTest::keyClick(&m_view, Qt::Key_X);
    QVERIFY(m_editor->setProperty("cursorPosition", 1));
    QSignalSpy edits(m_editor, SIGNAL(textEdited()));
    QFont font = m_field->property("font").value<QFont>();
    font.setPixelSize(32);
    QVERIFY(m_field->setProperty("font", font));
    QCOMPARE(text(), QStringLiteral("one\nx"));
    QVERIFY(std::abs(rectangle(4).y() - rectangle(0).y() - 48) < 0.02);
    QCOMPARE(m_editor->property("contentHeight").toReal(), 96.0);
    QCOMPARE(m_field->property("flickable").value<QQuickItem *>()->height(), 96.0);
    QCOMPARE(cursor(), 1);
    QCOMPARE(edits.count(), 0);
    QMetaObject::invokeMethod(m_editor, "undo");
    QMetaObject::invokeMethod(m_editor, "undo");
    QCOMPARE(text(), QStringLiteral("one"));
    QVERIFY(!canUndo());
    QMetaObject::invokeMethod(m_editor, "redo");
    QMetaObject::invokeMethod(m_editor, "redo");
    QCOMPARE(text(), QStringLiteral("one\nx"));
    QCOMPARE(m_editor->property("contentHeight").toReal(), 96.0);
}

static void sendComposed(QObject *editor, const QString &text, int cursor,
                         const QList<std::pair<int, int>> &parts)
{
    QList<QInputMethodEvent::Attribute> attributes = {
        { QInputMethodEvent::Cursor, cursor, 1, {} }
    };
    for (const auto &[start, length] : parts) {
        QTextCharFormat format;
        format.setUnderlineStyle(start == 0 ? QTextCharFormat::SingleUnderline
                                            : QTextCharFormat::DashUnderline);
        attributes << QInputMethodEvent::Attribute(QInputMethodEvent::TextFormat, start, length,
                                                   format);
    }
    QInputMethodEvent event(text, attributes);
    QCoreApplication::sendEvent(editor, &event);
}

void tst_EditorLines::composingJapanese_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<int>("position");
    QTest::newRow("in the middle of a line") << QStringLiteral("one\ntwo three\nfour") << 8;
    QTest::newRow("at a wrap")
            << QStringLiteral("a line that goes on to the end and over\nfour") << 33;
    QTest::newRow("on an empty line") << QStringLiteral("one\n\nfour") << 4;
    QTest::newRow("in an empty text") << QString() << 0;
}

// A long word in three parts, as a Japanese input method has it: it grows, its cursor moves in
// it, it wraps, and it is taken back or put in. All is laid out as the same letters would be as
// text.
void tst_EditorLines::composingJapanese()
{
    QFETCH(QString, text);
    QFETCH(int, position);
    const QString word = QString::fromUtf8("日本語の入力は長い文をひとつの変換で扱うことがある");
    load(text);
    auto *flickable = m_field->property("flickable").value<QQuickItem *>();
    const auto high = [flickable] { return flickable->property("contentHeight").toReal(); };
    const qreal before = high();

    // what the letters do as text
    QString whole = text;
    whole.insert(position, word);
    QVERIFY(m_field->setProperty("text", whole));
    const qreal expected = high();
    QVERIFY(expected > before);
    QList<QRectF> places;
    for (int i : { 0, 9, int(word.size()) })
        places << rectangle(position + i);

    for (const bool commits : { false, true }) {
        QVERIFY(m_field->setProperty("text", text));
        QVERIFY(m_editor->setProperty("cursorPosition", position));
        QSignalSpy edits(m_editor, SIGNAL(textEdited()));
        for (int length = 3; length < word.size(); length += 7)
            sendComposed(m_editor, word.left(length), length, { { 0, length } });
        const QList<std::pair<int, int>> parts = { { 0, 4 }, { 4, 10 }, { 14, int(word.size()) - 14 } };
        int n = 0;
        for (int i : { 0, 9, int(word.size()) }) {
            sendComposed(m_editor, word, i, parts);
            const QRectF cursor = m_editor->property("cursorRectangle").toRectF();
            QVERIFY2(std::abs(cursor.center().y() - places[n].center().y()) < 1
                             && std::abs(cursor.x() - places[n].x()) < 0.1,
                     qPrintable(QStringLiteral("at %1: %2, %3, expected %4, %5").arg(i).arg(cursor.x())
                                        .arg(cursor.y()).arg(places[n].x()).arg(places[n].y())));
            ++n;
        }
        QCOMPARE(high(), expected);
        QCOMPARE(this->text(), text);
        QCOMPARE(m_editor->property("preeditText").toString(), word);
        QInputMethodEvent end;
        if (commits)
            end.setCommitString(word);
        QCoreApplication::sendEvent(m_editor, &end);
        QCOMPARE(m_editor->property("preeditText").toString(), QString());
        QCOMPARE(this->text(), commits ? whole : text);
        QCOMPARE(high(), commits ? expected : before);
        QCOMPARE(cursor(), commits ? position + word.size() : position);
        if (commits) {
            QMetaObject::invokeMethod(m_editor, "undo");
            QCOMPARE(this->text(), text);
            QCOMPARE(high(), before);
        }
        QVERIFY(!canUndo());
    }
}

// Back to the begin and forth again over what was typed, composed and pasted
void tst_EditorLines::undoOverEverything()
{
    if (!ownClipboard())
        QSKIP(notOwnClipboard);
    load(QStringLiteral("one\ntwo"));
    auto *flickable = m_field->property("flickable").value<QQuickItem *>();
    QList<std::pair<QString, qreal>> states;
    const auto note = [&] {
        states << std::pair(text(), flickable->property("contentHeight").toReal());
    };
    note();
    QVERIFY(m_editor->setProperty("cursorPosition", 3));
    QTest::keyClick(&m_view, Qt::Key_Return);
    note();
    sendComposed(m_editor, QString::fromUtf8("日本"), 2, { { 0, 2 } });
    QInputMethodEvent commit;
    commit.setCommitString(QString::fromUtf8("日本"));
    QCoreApplication::sendEvent(m_editor, &commit);
    note();
    QGuiApplication::clipboard()->setText(QStringLiteral("A\nB\n\nC"));
    QTest::keyClick(&m_view, Qt::Key_V, Qt::ControlModifier);
    note();
    QMetaObject::invokeMethod(m_editor, "select", Q_ARG(int, 2), Q_ARG(int, 9));
    QTest::keyClick(&m_view, Qt::Key_Backspace);
    note();
    for (int round = 0; round < 2; ++round) {
        for (int i = states.size() - 2; i >= 0; --i) {
            QVERIFY(canUndo());
            QMetaObject::invokeMethod(m_editor, "undo");
            QCOMPARE(text(), states[i].first);
            QCOMPARE(flickable->property("contentHeight").toReal(), states[i].second);
            COMPARE_LINES();
        }
        QVERIFY(!canUndo());
        for (int i = 1; i < states.size(); ++i) {
            QVERIFY(canRedo());
            QMetaObject::invokeMethod(m_editor, "redo");
            QCOMPARE(text(), states[i].first);
            QCOMPARE(flickable->property("contentHeight").toReal(), states[i].second);
        }
        QVERIFY(!canRedo());
    }
}

// What a platform asks while a handle of the selection is dragged: by a point, at every height of
// three lines, the second and the third of one paragraph (Qt 6.11.3: qiostextinputoverlay.mm,
// updateFocalPoint:)
void tst_EditorLines::queriesOfAnInputMethod()
{
    load(QStringLiteral("first line\nsecond one that is too long for the field, which wraps it"));
    const auto query = [this](Qt::InputMethodQuery what, const QVariant &argument) {
        QVariant result;
        QMetaObject::invokeMethod(m_editor, "inputMethodQuery", Q_RETURN_ARG(QVariant, result),
                                  Q_ARG(Qt::InputMethodQuery, what), Q_ARG(QVariant, argument));
        return result;
    };
    int third = 11;
    while (rectangle(third).y() < 48)
        ++third;
    const QList<int> begins = { 0, 11, third };
    const QList<int> blocks = { 0, 11, 11 };
    for (int tenth = 1; tenth < 720; tenth += 2) {
        const qreal y = tenth / 10.0;
        const int line = int(y / 24);
        const int expected = begins[line] + 4;
        // the answer counts from the block of the cursor
        QVERIFY(m_editor->setProperty("cursorPosition", expected == 4 ? 8 : expected + 1));
        const QPointF point(rectangle(expected).x(), y);
        const int position = query(Qt::ImCursorPosition, point).toInt();
        QVERIFY2(position == expected - blocks[line],
                 qPrintable(QStringLiteral("y %1: %2, expected %3").arg(y).arg(position)
                                    .arg(expected - blocks[line])));
        if (tenth % 20 != 1)
            continue;
        // the handle's selection, as the platform sets it, and what it asks then
        QInputMethodEvent select({}, { { QInputMethodEvent::Selection, position, 3, {} } });
        QCoreApplication::sendEvent(m_editor, &select);
        QCOMPARE(m_editor->property("selectionStart").toInt(), expected);
        QCOMPARE(query(Qt::ImCurrentSelection, {}).toString(), text().mid(expected, 3));
        QCOMPARE(query(Qt::ImSurroundingText, {}).toString(),
                 text().section(QLatin1Char('\n'), line > 0, line > 0));
        QCOMPARE(query(Qt::ImAnchorRectangle, {}).toRectF(), rectangle(expected));
        QCOMPARE(query(Qt::ImCursorRectangle, {}).toRectF(), rectangle(expected + 3));
    }
}

// Qt cuts the handles of a selection off at this rectangle (qiostextinputoverlay.mm): it is what is
// seen of the text, with room for the knobs, and the rest of the answer is the editor's own
void tst_EditorLines::roomForTheHandles()
{
    load(QStringLiteral("1\n2\n3\n4\n5\n6\n7\n8\nlast"), "maxLines: 2");
    const auto *flickable = m_field->property("flickable").value<QQuickItem *>();
    QVERIFY(m_editor->height() > flickable->height());
    // the cursor at the end comes into view
    QTRY_COMPARE(flickable->property("contentY").toReal(), m_editor->height() - flickable->height());
    QInputMethodQueryEvent query(Qt::ImInputItemClipRectangle | Qt::ImSurroundingText
                                 | Qt::ImCursorPosition);
    QCoreApplication::sendEvent(m_editor, &query);
    QVERIFY(query.isAccepted());
    const QRectF seen = flickable->mapRectToItem(m_editor, QRectF(QPointF(), flickable->size()));
    QCOMPARE(query.value(Qt::ImInputItemClipRectangle).toRectF(), seen.adjusted(-7, -15, 7, 15));
    QCOMPARE(query.value(Qt::ImSurroundingText).toString(), QStringLiteral("last"));
    QCOMPARE(query.value(Qt::ImCursorPosition).toInt(), 4);

    // a selection that begins above what is seen
    QMetaObject::invokeMethod(m_editor, "selectAll");
    QVERIFY(seen.top() > 0);
    QInputMethodQueryEvent all(Qt::ImInputItemClipRectangle);
    QCoreApplication::sendEvent(m_editor, &all);
    QCOMPARE(all.value(Qt::ImInputItemClipRectangle).toRectF(), seen.adjusted(-7, 0, 7, 15));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Material3"));
    tst_EditorLines test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_editorlines.moc"
