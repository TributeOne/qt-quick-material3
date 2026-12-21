// SPDX-License-Identifier: BSD-3-Clause
#include "textfield/linelayout.h"
#include "typography/textleading.h"

#include <QtGui/QFontInfo>
#include <QtGui/QFontMetricsF>
#include <QtGui/QTextBlock>
#include <QtGui/QTextDocument>
#include <QtGui/QTextLayout>

#include <algorithm>
#include <cmath>

namespace Material3 {

LineLayout::LineLayout(QTextDocument *document, qreal lineHeight)
    : QAbstractTextDocumentLayout(document), m_lineHeight(lineHeight)
{
}

// Left is where a line begins, unless it is absolute, as for Qt's own layout (Qt 6.11.3:
// QGuiApplicationPrivate::visualAlignment(), which is private)
static Qt::Alignment visualAlignment(Qt::Alignment alignment, Qt::LayoutDirection direction)
{
    if (!(alignment & Qt::AlignHorizontal_Mask))
        alignment |= Qt::AlignLeft;
    if (direction == Qt::RightToLeft && !(alignment & Qt::AlignAbsolute)
        && (alignment & (Qt::AlignLeft | Qt::AlignRight))) {
        alignment ^= (Qt::AlignLeft | Qt::AlignRight);
    }
    return alignment | Qt::AlignAbsolute;
}

qreal LineLayout::longestLine() const
{
    qreal width = 0;
    for (QTextBlock block = document()->begin(); block.isValid(); block = block.next()) {
        const QTextLayout *layout = block.layout();
        for (int i = 0; i < layout->lineCount(); ++i)
            width = std::max(width, layout->lineAt(i).naturalTextWidth());
    }
    return width;
}

qreal LineLayout::naturalWidth() const
{
    qreal width = 0;
    for (QTextBlock block = document()->begin(); block.isValid(); block = block.next()) {
        QTextLayout layout(block.text(), document()->defaultFont());
        QTextOption option = document()->defaultTextOption();
        option.setWrapMode(QTextOption::NoWrap);
        option.setTextDirection(block.textDirection());
        layout.setTextOption(option);
        layout.beginLayout();
        for (QTextLine line = layout.createLine(); line.isValid(); line = layout.createLine()) {
            line.setLineWidth(1e6);
            width = std::max(width, line.naturalTextWidth());
        }
        layout.endLayout();
    }
    return width;
}

void LineLayout::draw(QPainter *, const PaintContext &) { }

int LineLayout::pageCount() const
{
    return 1;
}

QSizeF LineLayout::documentSize() const
{
    return { std::max(0.0, document()->textWidth()), m_lineCount * m_height };
}

QRectF LineLayout::frameBoundingRect(QTextFrame *) const
{
    return { QPointF(), documentSize() };
}

QRectF LineLayout::blockBoundingRect(const QTextBlock &block) const
{
    if (!block.isValid())
        return {};
    const QTextLayout *layout = block.layout();
    return { layout->position(),
             QSizeF(documentSize().width(), layout->lineCount() * m_height) };
}

int LineLayout::firstLineOf(const QTextBlock &block) const
{
    // lines of no height all lie at the top, as hitTest() and EditorLines::lineAt() take them
    if (m_height <= 0)
        return 0;
    return qRound(block.layout()->position().y() / m_height);
}

int LineLayout::hitTest(const QPointF &point, Qt::HitTestAccuracy accuracy) const
{
    if (m_height <= 0)
        return 0;
    const int wanted = qBound(0, int(std::floor(point.y() / m_height)), m_lineCount - 1);
    // the block by halves: a document finds one by its number in a tree
    int first = 0;
    int last = document()->blockCount() - 1;
    while (first < last) {
        const int middle = (first + last + 1) / 2;
        if (firstLineOf(document()->findBlockByNumber(middle)) <= wanted)
            first = middle;
        else
            last = middle - 1;
    }
    const QTextBlock block = document()->findBlockByNumber(first);
    const QTextLine line = block.layout()->lineAt(
            qBound(0, wanted - firstLineOf(block), block.layout()->lineCount() - 1));
    if (!line.isValid())
        return block.position();
    if (accuracy == Qt::ExactHit) {
        const QRectF letters = line.naturalTextRect().translated(block.layout()->position());
        return letters.contains(point)
                ? block.position() + line.xToCursor(point.x(), QTextLine::CursorOnCharacter)
                : -1;
    }
    return block.position() + line.xToCursor(point.x());
}

void LineLayout::documentChanged(int from, int charsRemoved, int charsAdded)
{
    Q_UNUSED(charsRemoved);
    // A document makes its root frame for the first one who asks, and after a new text anew. Qt's
    // own layout asks here; without it that is the thread that draws the text, which cannot make
    // a child of the document (Qt 6.11.3: qtextdocument_p.cpp:1423, qquicktextedit.cpp:2506).
    document()->rootFrame();
    const QFont font = document()->defaultFont();
    const int size = font.pixelSize() > 0 ? font.pixelSize() : QFontInfo(font).pixelSize();
    const QFontMetricsF metrics(font);
    const qreal height = m_style.lineHeight() == m_lineHeight
            ? m_style.pixelLineHeightFor(size)
            : TextLeading::pixelLineHeight(size, m_lineHeight);
    const qreal baseline = (height + metrics.ascent() - metrics.descent()) / 2;
    const bool otherLines = height != m_height || baseline != m_baseline;
    m_height = height;
    m_baseline = baseline;

    // Lines of no height keep no line number in their place (firstLineOf()): then the lines
    // are counted from the first block
    const bool fromTop = otherLines || height <= 0;
    const int end = otherLines ? document()->characterCount() : from + charsAdded;
    QTextBlock block = document()->findBlock(fromTop ? 0 : from);
    if (!block.isValid())
        block = document()->lastBlock();
    const bool sameBlocks = !fromTop && document()->blockCount() == m_blockCount;
    m_blockCount = document()->blockCount();

    const QTextBlock above = block.previous();
    int line = above.isValid() ? firstLineOf(above) + above.layout()->lineCount() : 0;
    for (; block.isValid(); block = block.next()) {
        QTextLayout *layout = block.layout();
        if (block.position() <= end || layout->lineCount() == 0)
            layOut(block);
        else if (sameBlocks && firstLineOf(block) == line)
            break; // this one and all below it are where they were
        layout->setPosition(QPointF(0, line * m_height));
        line += layout->lineCount();
    }
    if (!block.isValid())
        m_lineCount = std::max(1, line);

    emit documentSizeChanged(documentSize());
    emit update();
}

void LineLayout::layOut(const QTextBlock &block) const
{
    QTextLayout *layout = block.layout();
    QTextOption option = document()->defaultTextOption();
    const Qt::LayoutDirection direction = block.textDirection();
    option.setTextDirection(direction);
    // no width is one without an end, where nothing can stand
    const bool endless = document()->textWidth() <= 0;
    const qreal width = endless ? 1e6 : document()->textWidth();
    option.setAlignment(endless ? Qt::AlignLeft | Qt::AlignAbsolute
                                : visualAlignment(option.alignment(), direction));
    layout->setTextOption(option);
    layout->beginLayout();
    for (int i = 0;; ++i) {
        QTextLine line = layout->createLine();
        if (!line.isValid())
            break;
        line.setLineWidth(width);
        // one letter that is wider than the line
        if (line.naturalTextWidth() > width)
            line.setLineWidth(line.naturalTextWidth());
        // a line takes 64ths of a pixel and cuts off the rest
        const qreal y = i * m_height + m_baseline - line.ascent();
        line.setPosition(QPointF(0, std::round(y * 64) / 64));
    }
    layout->endLayout();
}

} // namespace Material3
