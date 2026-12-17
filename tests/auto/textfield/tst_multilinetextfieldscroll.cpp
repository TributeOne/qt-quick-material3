// SPDX-License-Identifier: BSD-3-Clause
#include "../ink/steppedscene.h"

#include "viewinsets/viewinsets.h"

#include "clipboardkeeper.h"

#include <QtGui/QClipboard>
#include <QtGui/QFontDatabase>
#include <QtGui/QInputMethodEvent>
#include <QtGui/QPointingDevice>
#include <QtGui/QWheelEvent>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>

#include <cmath>

using Material3::ViewInsets;

// How the text of a MultilineTextField scrolls in it, on the test's own clock
// (ink/steppedscene.h): to the line that is edited in 100 ms along fastOutSlowIn (flutter:
// widgets/editable_text.dart:4558-4559, :4624-4628), at once to where the user moves the cursor
// (:2776, :5171-5177), with a wheel and a finger, and what of it the page around sees.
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

class tst_MultilineTextFieldScroll : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void typing();
    void keysMoveAtOnce();
    void pageKeys();
    void returnOnTheLastVisibleLine();
    void paste();
    void setTextMovesNothing();
    void readOnly();
    void dragOfTheMouse();
    void wheel();
    void finger_data();
    void finger();
    void fingerOverATextThatFits_data();
    void fingerOverATextThatFits();
    void fingerThatScrollsThePageGivesNoFocus();
    void anotherScroller();
    void pageAround();
    void revealEnabled();
    void keyboard();
    void shorterText();

private:
    ClipboardKeeper m_clipboard;
    QPointingDevice *m_touch = nullptr;
};

#define COMPARE_NEAR(actual, expected)                                                        \
    do {                                                                                      \
        const qreal a = (actual);                                                             \
        const qreal e = (expected);                                                           \
        QVERIFY2(std::abs(a - e) < 0.03,                                                      \
                 qPrintable(QStringLiteral("%1, expected %2").arg(a).arg(e)));                \
    } while (false)

// A field of at most 4 lines, 96 high, at a place of a page that scrolls. The platform is one
// whose cursor is as high as the line.
static QByteArray pageQml(const QByteArray &more = {}, qreal y = 40, int lines = 10,
                          const QByteArray &platform = "Android")
{
    return "Item { width: 360; height: 400; Theme.brightness: Theme.Light; Theme.platform: Theme."
            + platform
            + "\n"
              "Theme.fontFamily: \"Roboto\"\n"
              "Flickable { objectName: \"page\"; anchors.fill: parent; contentHeight: 1200\n"
              "MultilineTextField { objectName: \"field\"; x: 20; y: "
            + QByteArray::number(y)
            + "; width: 300; maxLines: 4\n"
              "text: Array.from({ length: "
            + QByteArray::number(lines)
            + " }, (_, i) => \"Line \" + (i + 1)).join(\"\\n\")\n" + more + " } } }";
}

struct Page
{
    SteppedScene scene;
    QQuickItem *page = nullptr;
    QQuickItem *field = nullptr;
    QQuickItem *editor = nullptr;
    QQuickItem *flickable = nullptr;
    quint64 wheelTime = 1000;

    explicit Page(const QByteArray &qml) : scene(qml)
    {
        if (!scene.isValid())
            return;
        page = scene.find(QStringLiteral("page"));
        field = scene.find(QStringLiteral("field"));
        editor = field->property("editor").value<QQuickItem *>();
        flickable = field->property("flickable").value<QQuickItem *>();
    }

    QQuickWindow *window() const { return field->window(); }
    qreal contentY() const { return flickable->property("contentY").toReal(); }
    qreal pageY() const { return page->property("contentY").toReal(); }
    int cursor() const { return editor->property("cursorPosition").toInt(); }
    void setCursor(int position) { editor->setProperty("cursorPosition", position); }
    QPoint at(qreal x, qreal y) const { return flickable->mapToScene(QPointF(x, y)).toPoint(); }

    // Draws a frame. No animation moves on: that is SteppedScene::step().
    void frame()
    {
        QSignalSpy spy(window(), &QQuickWindow::afterAnimating);
        window()->update();
        QVERIFY(spy.wait(5000));
    }
    // Time passes in frames of 10 ms
    void pass(int milliseconds)
    {
        scene.step(0);
        for (int time = 0; time < milliseconds; time += 10) {
            scene.step(10);
            frame();
        }
    }
    void focus()
    {
        field->forceActiveFocus();
        QVERIFY(editor->hasActiveFocus());
        frame();
        pass(100);
    }
    void wheel(int angle, QPoint at)
    {
        QWheelEvent event(at, window()->mapToGlobal(at), {}, { 0, angle }, Qt::NoButton, {},
                          Qt::NoScrollPhase, false);
        // a Flickable takes no second event of the same time
        event.setTimestamp(wheelTime += 500);
        QCoreApplication::sendEvent(window(), &event);
    }
};

void tst_MultilineTextFieldScroll::initTestCase()
{
    QVERIFY(QFontDatabase::addApplicationFont(
                    QFINDTESTDATA("../../../tools/golden/fonts/Roboto-Regular.ttf")) >= 0);
    m_touch = QTest::createTouchDevice();
    // the first window of the program loses its activation (steppedscene.h)
    SteppedScene scene("Item { width: 100; height: 100 }");
    QVERIFY(scene.isValid());
}

// At the focus the text goes to the cursor, which is at its end (flutter: widgets/
// editable_text.dart:4947, :4976-4979), and while the user types, to the edge and no further
void tst_MultilineTextFieldScroll::typing()
{
    Page p(pageQml());
    QVERIFY(p.scene.isValid());
    QCOMPARE(p.contentY(), 0.0);
    p.field->forceActiveFocus();
    p.frame();
    p.scene.step(0);
    p.scene.step(50);
    QVERIFY(p.contentY() > 10 && p.contentY() < 140);
    p.pass(60);
    COMPARE_NEAR(p.contentY(), 144); // 10 lines, of which 4 show

    QTest::keyClick(p.window(), Qt::Key_Return);
    p.frame();
    QVERIFY(p.contentY() < 146);
    p.pass(50);
    QVERIFY(p.contentY() > 150 && p.contentY() < 168);
    p.pass(60);
    COMPARE_NEAR(p.contentY(), 168);

    // a line above what shows: to the upper edge
    p.setCursor(0);
    p.frame();
    p.flickable->setProperty("contentY", 100.0);
    QTest::keyClick(p.window(), Qt::Key_X);
    p.frame();
    p.pass(100);
    COMPARE_NEAR(p.contentY(), 0);
    // one that shows moves nothing
    QTest::keyClick(p.window(), Qt::Key_X);
    p.frame();
    p.pass(100);
    COMPARE_NEAR(p.contentY(), 0);
    // what is composed is followed too
    p.flickable->setProperty("contentY", 100.0);
    QInputMethodEvent compose(QStringLiteral("word"), {});
    QCoreApplication::sendEvent(p.editor, &compose);
    p.frame();
    p.pass(100);
    COMPARE_NEAR(p.contentY(), 0);
}

void tst_MultilineTextFieldScroll::keysMoveAtOnce()
{
    Page p(pageQml());
    QVERIFY(p.scene.isValid());
    p.focus();
    COMPARE_NEAR(p.contentY(), 144);
    for (int line = 8; line >= 0; --line) {
        QTest::keyClick(p.window(), Qt::Key_Up);
        p.frame();
        COMPARE_NEAR(p.contentY(), std::min(144, line * 24));
    }
    for (int line = 1; line < 10; ++line) {
        QTest::keyClick(p.window(), Qt::Key_Down);
        p.frame();
        COMPARE_NEAR(p.contentY(), std::max(0, (line - 3) * 24));
    }
    QCOMPARE(p.pageY(), 0.0);
}

// The cursor goes as far as the field shows; on iOS and macOS the text scrolls by 0.8 of that
// without it (flutter: widgets/default_text_editing_shortcuts.dart:267-291, :695-715; widgets/
// scrollable_helpers.dart:446)
void tst_MultilineTextFieldScroll::pageKeys()
{
    {
        Page p(pageQml());
        QVERIFY(p.scene.isValid());
        p.setCursor(2);
        p.focus();
        COMPARE_NEAR(p.contentY(), 0);
        const QList<std::pair<int, qreal>> down = { { 30, 24 }, { 58, 120 }, { 70, 144 } };
        for (const auto &[position, y] : down) {
            QTest::keyClick(p.window(), Qt::Key_PageDown);
            p.frame();
            QCOMPARE(p.cursor(), position); // two letters into lines 5 and 9, then the end
            COMPARE_NEAR(p.contentY(), y);
        }
        QTest::keyClick(p.window(), Qt::Key_PageUp, Qt::ShiftModifier);
        p.frame();
        QVERIFY(p.editor->property("selectedText").toString().endsWith(QStringLiteral("Line 10")));
        QCOMPARE(p.editor->property("selectedText").toString().count(QChar(QLatin1Char('\n'))), 4);
        for (int i = 0; i < 3; ++i)
            QTest::keyClick(p.window(), Qt::Key_PageUp);
        p.frame();
        QCOMPARE(p.cursor(), 0);
        COMPARE_NEAR(p.contentY(), 0);
    }
    Page p(pageQml({}, 40, 10, "MacOS"));
    QVERIFY(p.scene.isValid());
    p.setCursor(2);
    p.focus();
    for (const qreal y : { 76.8, 144.0 }) {
        QTest::keyClick(p.window(), Qt::Key_PageDown);
        p.frame();
        COMPARE_NEAR(p.contentY(), y);
        QCOMPARE(p.cursor(), 2);
    }
    QTest::keyClick(p.window(), Qt::Key_PageUp);
    p.frame();
    COMPARE_NEAR(p.contentY(), 144 - 76.8);
    QCOMPARE(p.pageY(), 0.0);
}

void tst_MultilineTextFieldScroll::returnOnTheLastVisibleLine()
{
    Page p(pageQml());
    QVERIFY(p.scene.isValid());
    p.setCursor(27); // the end of "Line 4"
    p.focus();
    COMPARE_NEAR(p.contentY(), 0);
    QTest::keyClick(p.window(), Qt::Key_Return);
    p.frame();
    p.pass(100);
    COMPARE_NEAR(p.contentY(), 24);
    QCOMPARE(p.flickable->property("contentHeight").toReal(), 264.0);
}

// Many lines in the middle: the last of them shows, at the lower edge
void tst_MultilineTextFieldScroll::paste()
{
    if (!ownClipboard())
        QSKIP(notOwnClipboard);
    Page p(pageQml());
    QVERIFY(p.scene.isValid());
    p.setCursor(27);
    p.focus();
    QGuiApplication::clipboard()->setText(QString(QStringLiteral("pasted\n")).repeated(50));
    QTest::keyClick(p.window(), Qt::Key_V, Qt::ControlModifier);
    p.frame();
    p.pass(100);
    QCOMPARE(p.flickable->property("contentHeight").toReal(), 1440.0);
    COMPARE_NEAR(p.contentY(), (4 + 50) * 24 - 96);
    QMetaObject::invokeMethod(p.editor, "undo");
    p.frame();
    p.pass(300);
    QCOMPARE(p.flickable->property("contentHeight").toReal(), 240.0);
    QVERIFY(p.contentY() <= 144);
}

// A text that the program sets leaves the text where it is, with the focus too (flutter:
// widgets/editable_text.dart:3722-3725)
void tst_MultilineTextFieldScroll::setTextMovesNothing()
{
    Page p(pageQml());
    QVERIFY(p.scene.isValid());
    p.focus();
    p.flickable->setProperty("contentY", 48.0);
    p.field->setProperty("text", QStringLiteral("1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12"));
    p.frame();
    p.pass(100);
    COMPARE_NEAR(p.contentY(), 48);
    QTest::keyClick(p.window(), Qt::Key_X);
    p.frame();
    p.pass(100);
    COMPARE_NEAR(p.contentY(), 192);
}

// The selection of a text that can only be read is followed, the focus moves nothing (flutter:
// widgets/editable_text.dart:4947, :5147-5152)
void tst_MultilineTextFieldScroll::readOnly()
{
    Page p(pageQml("readOnly: true; editor.selectByKeyboard: true"));
    QVERIFY(p.scene.isValid());
    p.focus();
    COMPARE_NEAR(p.contentY(), 0);
    QMetaObject::invokeMethod(p.editor, "moveCursorSelection", Q_ARG(int, 3));
    p.frame();
    QMetaObject::invokeMethod(p.editor, "moveCursorSelection", Q_ARG(int, 40));
    p.frame();
    COMPARE_NEAR(p.contentY(), 48); // "Line 6"
}

// The mouse selects, and where it is dragged out of the field the text comes after it
void tst_MultilineTextFieldScroll::dragOfTheMouse()
{
    Page p(pageQml());
    QVERIFY(p.scene.isValid());
    p.setCursor(0);
    p.focus();
    QTest::mousePress(p.window(), Qt::LeftButton, {}, p.at(1, 12));
    SKIP_IF_ACTIVATION_LOST(p.scene);
    QTest::mouseMove(p.window(), p.at(1, 60));
    p.frame();
    COMPARE_NEAR(p.contentY(), 0);
    QCOMPARE(p.cursor(), 14);
    qreal last = 0;
    for (int i = 0; i < 6; ++i) {
        QTest::mouseMove(p.window(), p.at(1 + i % 2, 110));
        p.frame();
        QVERIFY(p.contentY() > last || p.contentY() == 144);
        last = p.contentY();
    }
    COMPARE_NEAR(p.contentY(), 144);
    QCOMPARE(p.editor->property("selectionStart").toInt(), 0);
    QVERIFY(p.editor->property("selectionEnd").toInt() >= 63);
    QTest::mouseRelease(p.window(), Qt::LeftButton, {}, p.at(1, 110));
    QCOMPARE(p.pageY(), 0.0);
}

// A wheel scrolls the text to its end, and then the page (flutter: widgets/scrollable.dart,
// _receivedPointerSignal())
void tst_MultilineTextFieldScroll::wheel()
{
    Page p(pageQml());
    QVERIFY(p.scene.isValid());
    const QPoint at = p.at(50, 40);
    // a step is 3 lines of 24 here
    for (const qreal y : { 72.0, 144.0 }) {
        p.wheel(-120, at);
        p.pass(500);
        COMPARE_NEAR(p.contentY(), y);
        QCOMPARE(p.pageY(), 0.0);
    }
    p.wheel(-120, at);
    p.pass(500);
    QVERIFY(p.pageY() > 0);
    COMPARE_NEAR(p.contentY(), 144);
    QVERIFY(!p.field->hasActiveFocus());
}

void tst_MultilineTextFieldScroll::finger_data()
{
    QTest::addColumn<QByteArray>("platform");
    QTest::newRow("ios") << QByteArray("IOS");
    QTest::newRow("android") << QByteArray("Android");
}

// A finger scrolls the text and neither selects, nor gives the focus, nor moves the page
void tst_MultilineTextFieldScroll::finger()
{
    QFETCH(QByteArray, platform);
    Page p(pageQml({}, 40, 10, platform));
    QVERIFY(p.scene.isValid());
    QTest::touchEvent(p.window(), m_touch).press(0, p.at(60, 80), p.window());
    SKIP_IF_ACTIVATION_LOST(p.scene);
    for (int y = 78; y >= 20; y -= 2) {
        QTest::touchEvent(p.window(), m_touch).move(0, p.at(60, y), p.window());
        p.frame();
    }
    const qreal place = p.contentY();
    QTest::touchEvent(p.window(), m_touch).release(0, p.at(60, 20), p.window());
    QVERIFY2(place > 30 && place < 61, QByteArray::number(place));
    QCOMPARE(p.pageY(), 0.0);
    QVERIFY(!p.field->hasActiveFocus());
    QCOMPARE(p.editor->property("selectedText").toString(), QString());
}

void tst_MultilineTextFieldScroll::fingerOverATextThatFits_data()
{
    finger_data();
}

// Nothing to scroll in the field: the page has the drag
void tst_MultilineTextFieldScroll::fingerOverATextThatFits()
{
    QFETCH(QByteArray, platform);
    Page p(pageQml({}, 40, 3, platform));
    QVERIFY(p.scene.isValid());
    const QPoint from = p.at(60, 60);
    QTest::touchEvent(p.window(), m_touch).press(0, from, p.window());
    SKIP_IF_ACTIVATION_LOST(p.scene);
    for (int way = 2; way <= 60; way += 2) {
        QTest::touchEvent(p.window(), m_touch).move(0, from - QPoint(0, way), p.window());
        p.frame();
    }
    QVERIFY(p.pageY() > 20);
    QCOMPARE(p.contentY(), 0.0);
    QTest::touchEvent(p.window(), m_touch).release(0, from - QPoint(0, 60), p.window());
    QVERIFY(!p.field->hasActiveFocus());
}

// The same beside the text, on the padding
void tst_MultilineTextFieldScroll::fingerThatScrollsThePageGivesNoFocus()
{
    Page p(pageQml("border: TextField.Outline"));
    QVERIFY(p.scene.isValid());
    const QPoint from = p.field->mapToScene(QPointF(8, 100)).toPoint();
    QTest::touchEvent(p.window(), m_touch).press(0, from, p.window());
    SKIP_IF_ACTIVATION_LOST(p.scene);
    for (int way = 2; way <= 60; way += 2) {
        QTest::touchEvent(p.window(), m_touch).move(0, from - QPoint(0, way), p.window());
        p.frame();
    }
    QVERIFY(p.pageY() > 20);
    QTest::touchEvent(p.window(), m_touch).release(0, from - QPoint(0, 60), p.window());
    QVERIFY(!p.field->hasActiveFocus());
}

// A scroller of the app's that has taken the Flickable over: it is not interactive and contentY
// is written from outside. Typing brings the line back all the same, and a writer ends that.
void tst_MultilineTextFieldScroll::anotherScroller()
{
    Page p(pageQml());
    QVERIFY(p.scene.isValid());
    p.flickable->setProperty("interactive", false);
    p.focus();
    COMPARE_NEAR(p.contentY(), 144);
    p.flickable->setProperty("contentY", 30.5);
    p.frame();
    p.pass(100);
    COMPARE_NEAR(p.contentY(), 30.5);
    QTest::keyClick(p.window(), Qt::Key_X);
    p.frame();
    p.pass(40);
    QVERIFY(p.contentY() > 31);
    p.flickable->setProperty("contentY", 20.25);
    p.pass(100);
    COMPARE_NEAR(p.contentY(), 20.25);
    QTest::keyClick(p.window(), Qt::Key_X);
    p.frame();
    p.pass(100);
    COMPARE_NEAR(p.contentY(), 144);
}

// The page brings the line into view with scrollPadding, where it will be once the text has
// scrolled too
void tst_MultilineTextFieldScroll::pageAround()
{
    Page p(pageQml({}, 700));
    QVERIFY(p.scene.isValid());
    p.focus();
    COMPARE_NEAR(p.contentY(), 144);
    // the last line that shows: the field begins at 700, its text 12 below
    // (underline, no label), the line ends at 96 of it
    const qreal bottom = p.flickable->mapRectToItem(p.page, QRectF(0, 0, 10, 96)).bottom();
    COMPARE_NEAR(bottom, 400 - 20);
    // moving the cursor alone scrolls the text and not the page
    p.page->setProperty("contentY", 0.0);
    for (int i = 0; i < 9; ++i)
        QTest::keyClick(p.window(), Qt::Key_Up);
    p.frame();
    p.pass(100);
    COMPARE_NEAR(p.contentY(), 0);
    COMPARE_NEAR(p.pageY(), 0);
}

// revealEnabled is about the page: the line shows in the field in any case
void tst_MultilineTextFieldScroll::revealEnabled()
{
    Page p(pageQml("revealEnabled: false", 700));
    QVERIFY(p.scene.isValid());
    p.focus();
    COMPARE_NEAR(p.contentY(), 144);
    COMPARE_NEAR(p.pageY(), 0);
}

// The keyboard comes up over a field that fills a window: the line that is edited goes above it
void tst_MultilineTextFieldScroll::keyboard()
{
    Page p("Item { width: 360; height: 400; Theme.brightness: Theme.Light; Theme.platform: Theme.Android\n"
           "Item { objectName: \"page\"; property real contentY }\n"
           "MultilineTextField { objectName: \"field\"; anchors.fill: parent; border: TextField.Outline\n"
           "text: Array.from({ length: 60 }, (_, i) => \"Line \" + (i + 1)).join(\"\\n\")\n"
           "Component.onCompleted: flickable.bottomMargin = Qt.binding(() => ViewInsets.bottom) } }");
    QVERIFY(p.scene.isValid());
    p.focus();
    auto *insets = qmlEngine(p.field)->singletonInstance<ViewInsets *>("Material3", "ViewInsets");
    insets->setBottom(200);
    p.frame();
    const QRectF cursor = p.editor->mapRectToScene(p.editor->property("cursorRectangle").toRectF());
    QVERIFY2(cursor.bottom() <= 200 && cursor.bottom() > 150, QByteArray::number(cursor.bottom()));
}

void tst_MultilineTextFieldScroll::shorterText()
{
    Page p(pageQml());
    QVERIFY(p.scene.isValid());
    p.focus();
    COMPARE_NEAR(p.contentY(), 144);
    QMetaObject::invokeMethod(p.editor, "remove", Q_ARG(int, 13), Q_ARG(int, 63));
    p.frame();
    p.pass(300);
    COMPARE_NEAR(p.contentY(), 0);
    QCOMPARE(p.field->height(), 64.0); // two lines and the content padding of 8
}

int main(int argc, char *argv[])
{
    return steppedSceneMain<tst_MultilineTextFieldScroll>(argc, argv);
}

#include "tst_multilinetextfieldscroll.moc"
