// SPDX-License-Identifier: BSD-3-Clause
#include "color/colorscheme.h"
#include "textfield/linelayout.h"
#include "theme/theme.h"
#include "typography/textstyle.h"
#include "typography/texttheme.h"
#include "typography/typography.h"

#include <QtGui/QFontDatabase>
#include <QtGui/QFontInfo>
#include <QtGui/QFontMetricsF>
#include <QtGui/QGuiApplication>
#include <QtGui/QTextBlock>
#include <QtGui/QTextCursor>
#include <QtGui/QTextDocument>
#include <QtGui/QTextFrame>
#include <QtGui/QTextLayout>
#include <QtCore/QRandomGenerator>
#include <QtTest/QTest>

#include <cmath>
#include <memory>

using Material3::LineLayout;
using namespace Material3;

// The document layout alone: where its lines are, that a change of a part leaves the document as
// one that is laid out as a whole, and that it wraps and finds places in a line as Qt's own does.
class tst_LineLayout : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void lines_data();
    void lines();
    void wrapsAsQt_data();
    void wrapsAsQt();
    void changesOfAPart();
    void placesInALine_data();
    void placesInALine();
    void exactHit();
    void longestLine();
    void otherFont();
    void lineOfAStyle();
    void linesOfNoHeight();
    void rootFrameIsThere();
};

static std::unique_ptr<QTextDocument> made(const QString &text, qreal width = 200, bool own = true)
{
    auto document = std::make_unique<QTextDocument>();
    QFont font(QStringLiteral("Roboto"));
    font.setPixelSize(16);
    document->setDefaultFont(font);
    document->setDocumentMargin(0);
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    document->setDefaultTextOption(option);
    document->setTextWidth(width);
    if (own)
        document->setDocumentLayout(new LineLayout(document.get(), 1.5));
    document->setPlainText(text);
    return document;
}

// Every line of a document: its first position, its width, and the place of its baseline
struct Line
{
    int start;
    qreal x;
    qreal width;
    qreal baseline;
    bool operator==(const Line &other) const
    {
        return start == other.start && std::abs(x - other.x) < 0.02
                && std::abs(width - other.width) < 0.02 && std::abs(baseline - other.baseline) < 0.02;
    }
};

static QList<Line> linesOf(const QTextDocument *document)
{
    QList<Line> lines;
    for (QTextBlock block = document->begin(); block.isValid(); block = block.next()) {
        const QPointF place = document->documentLayout()->blockBoundingRect(block).topLeft();
        for (int i = 0; i < block.layout()->lineCount(); ++i) {
            const QTextLine line = block.layout()->lineAt(i);
            lines << Line { block.position() + line.textStart(), line.naturalTextRect().x(),
                            line.naturalTextWidth(), place.y() + line.y() + line.ascent() };
        }
    }
    return lines;
}

static const QString hebrew = QString::fromUtf8("שלום עולם שלום עולם שלום עולם שלום עולם");

void tst_LineLayout::initTestCase()
{
    QVERIFY(QFontDatabase::addApplicationFont(
                    QFINDTESTDATA("../../../tools/golden/fonts/Roboto-Regular.ttf")) >= 0);
}

static void texts()
{
    QTest::addColumn<QString>("text");
    QTest::newRow("nothing") << QString();
    QTest::newRow("one") << QStringLiteral("one");
    QTest::newRow("an empty line at the end") << QStringLiteral("one\n");
    QTest::newRow("empty lines") << QStringLiteral("\n\n");
    QTest::newRow("wrapped") << QStringLiteral("a text that is longer than a line, and then\nanother");
    QTest::newRow("a long word") << QString(60, QLatin1Char('m'));
    QTest::newRow("spaces") << QStringLiteral("one     ") + QString(70, QLatin1Char(' ')) + QStringLiteral("two");
    QTest::newRow("a line separator") << QStringLiteral("one") + QChar(QChar::LineSeparator) + QStringLiteral("two");
    QTest::newRow("right to left") << hebrew;
    QTest::newRow("mixed lines") << hebrew + QStringLiteral("\nleft to right\n") + hebrew;
    QTest::newRow("mixed in a line") << QStringLiteral("left ") + hebrew + QStringLiteral(" right again");
    QTest::newRow("other fonts") << QString::fromUtf8("नमस्ते ไทย\n漢字かな交じり文が折り返されるところまで続く長い行\nAg");
    QTest::newRow("tab") << QStringLiteral("a\tb\tc");
}

void tst_LineLayout::lines_data()
{
    texts();
}

void tst_LineLayout::lines()
{
    QFETCH(QString, text);
    const auto document = made(text);
    const auto *layout = static_cast<LineLayout *>(document->documentLayout());
    QFont font = document->defaultFont();
    const QFontMetricsF metrics(font);
    const qreal baseline = (24 + metrics.ascent() - metrics.descent()) / 2;
    QCOMPARE(layout->pixelLineHeight(), 24.0);
    const QList<Line> lines = linesOf(document.get());
    QCOMPARE(layout->lineCount(), lines.size());
    QCOMPARE(document->size(), QSizeF(200, lines.size() * 24));
    for (int i = 0; i < lines.size(); ++i)
        QVERIFY(std::abs(lines[i].baseline - (i * 24 + baseline)) < 0.02);
    qreal y = 0;
    for (QTextBlock block = document->begin(); block.isValid(); block = block.next()) {
        const QRectF rect = layout->blockBoundingRect(block);
        QCOMPARE(rect.y(), y);
        QCOMPARE(rect.height(), block.layout()->lineCount() * 24.0);
        y += rect.height();
    }
}

void tst_LineLayout::wrapsAsQt_data()
{
    texts();
}

// The same lines with the same places sideways, at every width
void tst_LineLayout::wrapsAsQt()
{
    QFETCH(QString, text);
    const auto own = made(text);
    const auto qt = made(text, 200, false);
    for (const qreal width : { 200.0, 90.0, 333.3, 12.0, 200.0 }) {
        own->setTextWidth(width);
        qt->setTextWidth(width);
        const QList<Line> a = linesOf(own.get());
        const QList<Line> b = linesOf(qt.get());
        QCOMPARE(a.size(), b.size());
        for (int i = 0; i < a.size(); ++i) {
            QVERIFY2(a[i].start == b[i].start && std::abs(a[i].x - b[i].x) < 0.02
                             && std::abs(a[i].width - b[i].width) < 0.02,
                     qPrintable(QStringLiteral("width %1, line %2: %3 x %4, Qt %5 x %6").arg(width).arg(i)
                                        .arg(a[i].start).arg(a[i].x).arg(b[i].start).arg(b[i].x)));
        }
        QCOMPARE(own->size().height(), a.size() * 24.0);
    }
}

// Typing, taking away, pasting, undo and redo at any place: after each the document is as one
// that was made with the text
void tst_LineLayout::changesOfAPart()
{
    QRandomGenerator random(20261213);
    const auto document = made(QStringLiteral("one\ntwo\nthree"));
    const QStringList pieces = { QStringLiteral("x"), QStringLiteral("\n"), QStringLiteral("a longer piece "),
                                 QStringLiteral("\n\n"), QStringLiteral("A\nB\nC"),
                                 QString::fromUtf8("日本語"), hebrew, QStringLiteral(" ") };
    for (int i = 0; i < 600; ++i) {
        QTextCursor cursor(document.get());
        const int length = document->characterCount() - 1;
        const int from = random.bounded(length + 1);
        cursor.setPosition(from);
        switch (random.bounded(5)) {
        case 0:
        case 1:
            cursor.insertText(pieces[random.bounded(pieces.size())]);
            break;
        case 2:
            cursor.setPosition(std::min(length, from + int(random.bounded(40))), QTextCursor::KeepAnchor);
            cursor.removeSelectedText();
            break;
        case 3:
            document->undo();
            break;
        case 4:
            document->redo();
            break;
        }
        const auto whole = made(document->toPlainText());
        const QList<Line> a = linesOf(document.get());
        QVERIFY2(a == linesOf(whole.get()), qPrintable(QStringLiteral("change %1").arg(i)));
        QCOMPARE(document->size(), whole->size());
        QCOMPARE(static_cast<LineLayout *>(document->documentLayout())->lineCount(), a.size());
    }
}

void tst_LineLayout::placesInALine_data()
{
    QTest::addColumn<QString>("text");
    QTest::newRow("left to right") << QStringLiteral("some words");
    QTest::newRow("right to left") << QString::fromUtf8("שלום עולם");
    QTest::newRow("surrogate pairs") << QString::fromUtf8("a😀b👍🏽c");
    QTest::newRow("combining marks") << QString::fromUtf8("éä́o n");
    QTest::newRow("a family") << QString::fromUtf8("a👨‍👩‍👧b");
    QTest::newRow("mixed") << QString::fromUtf8("ab שלום cd");
}

// A press and the way of the cursor stop where they do in Qt's own layout, never within a letter
void tst_LineLayout::placesInALine()
{
    QFETCH(QString, text);
    const auto own = made(text);
    const auto qt = made(text, 200, false);
    for (qreal x = -10; x < 210; x += 1) {
        const int position = own->documentLayout()->hitTest({ x, 12 }, Qt::FuzzyHit);
        QCOMPARE(position, qt->documentLayout()->hitTest({ x, 9 }, Qt::FuzzyHit));
        QVERIFY(own->firstBlock().layout()->isValidCursorPosition(position));
        // above and below the text it is the same place
        QCOMPARE(own->documentLayout()->hitTest({ x, -30 }, Qt::FuzzyHit), position);
        QCOMPARE(own->documentLayout()->hitTest({ x, 90 }, Qt::FuzzyHit), position);
    }
    QTextCursor a(own.get());
    QTextCursor b(qt.get());
    while (b.movePosition(QTextCursor::NextCharacter)) {
        QVERIFY(a.movePosition(QTextCursor::NextCharacter));
        QCOMPARE(a.position(), b.position());
    }
    QVERIFY(a.atEnd());
}

void tst_LineLayout::exactHit()
{
    const auto document = made(QStringLiteral("one\ntwo"));
    const auto *layout = document->documentLayout();
    QCOMPARE(layout->hitTest({ 5, 12 }, Qt::ExactHit), 0);
    QCOMPARE(layout->hitTest({ 5, 36 }, Qt::ExactHit), 4);
    QCOMPARE(layout->hitTest({ 150, 12 }, Qt::ExactHit), -1);
    QCOMPARE(layout->hitTest({ 5, 24 }, Qt::ExactHit), -1);
    QCOMPARE(layout->hitTest({ 5, 80 }, Qt::ExactHit), -1);
}

// As Qt's layout says for idealWidth()
void tst_LineLayout::longestLine()
{
    for (const char *text : { "", "a\na longer one\nb", "a text that is longer than a line, and then\nb" }) {
        const auto own = made(QString::fromLatin1(text));
        const auto qt = made(QString::fromLatin1(text), 200, false);
        QVERIFY(std::abs(static_cast<LineLayout *>(own->documentLayout())->longestLine()
                         - qt->idealWidth()) < 0.05);
        QCOMPARE(own->idealWidth(), 200.0);
    }
}

void tst_LineLayout::otherFont()
{
    const auto document = made(QStringLiteral("one\ntwo\nthree"));
    QFont font = document->defaultFont();
    font.setPixelSize(20);
    document->setDefaultFont(font);
    QCOMPARE(document->size().height(), 90.0);
    QCOMPARE(document->documentLayout()->hitTest({ 0, 59 }, Qt::FuzzyHit), 4);
    QCOMPARE(document->documentLayout()->hitTest({ 0, 61 }, Qt::FuzzyHit), 8);
    // a font by points has a size in pixels too
    font.setPointSizeF(18);
    document->setDefaultFont(font);
    QCOMPARE(document->size().height(),
             3 * std::round(1.5 * QFontInfo(font).pixelSize()));
}

// With the style the font is from, a font of the style's size has the style's line, the
// multiple of the scaled size before it was rounded (flutter 3.47.9:
// painting/text_style.dart:1419-1420; decision 0026): bodyLarge (16 and 1.5) at 1.1 has a
// font of 18 (17.6) and lines of 26 (26.4), not 27 (18 * 1.5). Another size, or another
// multiple than the style's, keeps the multiple of the size.
void tst_LineLayout::lineOfAStyle()
{
    const auto document = made(QStringLiteral("one\ntwo"));
    const TextStyle style = Typography::textTheme(Theme::Android, ColorScheme::light(), QString(),
                                                  1.1)
                                    .bodyLarge();
    QCOMPARE(style.font().pixelSize(), 18);
    QFont font = document->defaultFont();
    font.setPixelSize(18);
    document->setDefaultFont(font);
    QCOMPARE(document->size().height(), 54.0);
    auto *layout = static_cast<LineLayout *>(document->documentLayout());
    layout->setTextStyle(style);
    document->markContentsDirty(0, document->characterCount());
    QCOMPARE(layout->pixelLineHeight(), 26.0);
    QCOMPARE(document->size().height(), 52.0);
    // another size
    font.setPixelSize(20);
    document->setDefaultFont(font);
    QCOMPARE(layout->pixelLineHeight(), 30.0);
    // another multiple
    font.setPixelSize(18);
    document->setDefaultFont(font);
    layout->setLineHeight(1.43);
    document->markContentsDirty(0, document->characterCount());
    QCOMPARE(layout->pixelLineHeight(), 26.0); // 18 * 1.43 = 25.74
    layout->setLineHeight(1.6);
    document->markContentsDirty(0, document->characterCount());
    QCOMPARE(layout->pixelLineHeight(), 29.0); // 28.8, not 17.6 * 1.6 = 28.16
}

// A line of no height (a multiple times a font of one pixel that rounds to 0) puts every
// line at the top, as hit testing and EditorLines::lineAt() take it, and changes of a later
// paragraph find the paragraphs where they are
void tst_LineLayout::linesOfNoHeight()
{
    auto document = std::make_unique<QTextDocument>();
    QFont font(QStringLiteral("Roboto"));
    font.setPixelSize(1);
    document->setDefaultFont(font);
    document->setDocumentMargin(0);
    document->setTextWidth(200);
    auto *layout = new LineLayout(document.get(), 0.3);
    document->setDocumentLayout(layout);
    document->setPlainText(QStringLiteral("one\ntwo\nthree"));
    QCOMPARE(layout->pixelLineHeight(), 0.0);
    QTextCursor cursor(document->findBlockByNumber(1));
    cursor.movePosition(QTextCursor::EndOfBlock);
    cursor.insertText(QStringLiteral(" more"));
    cursor.insertBlock();
    cursor.insertText(QStringLiteral("four"));
    QCOMPARE(document->blockCount(), 4);
    QCOMPARE(layout->lineCount(), 4);
    for (QTextBlock block = document->begin(); block.isValid(); block = block.next()) {
        QCOMPARE(block.layout()->position(), QPointF(0, 0));
        QCOMPARE(layout->blockBoundingRect(block).height(), 0.0);
    }
    QCOMPARE(document->size().height(), 0.0);
    QCOMPARE(layout->hitTest(QPointF(1, 5), Qt::FuzzyHit), 0);
}

// The thread that draws must not be the first to ask for it: it would make it there, and crash
void tst_LineLayout::rootFrameIsThere()
{
    const auto document = made(QStringLiteral("text"));
    QVERIFY(document->findChild<QTextFrame *>());
    document->clear();
    QVERIFY(document->findChild<QTextFrame *>());
    document->setPlainText(QStringLiteral("another"));
    QVERIFY(document->findChild<QTextFrame *>());
}

QTEST_MAIN(tst_LineLayout)
#include "tst_linelayout.moc"
