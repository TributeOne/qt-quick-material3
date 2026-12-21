// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include "typography/textstyle.h"

#include <QtGui/QAbstractTextDocumentLayout>

QT_BEGIN_NAMESPACE
class QTextBlock;
class QTextLayout;
QT_END_NAMESPACE

namespace Material3 {

// The layout of a document of plain text whose lines have the height the source's styles give
// them: the same for every line, with the letters in its middle (textleading.h). Not for apps;
// it is what gives a TextEdit a line height, which it has none of.
//
//     document->setDocumentLayout(new LineLayout(document, 1.5));
//
// lineHeight is the source's height of a style, the multiple of the font's size. The font is the
// document's own, so another size has other lines at once, and undo knows nothing of it.
//
// Why not the line height of a block's format (QTextBlockFormat::setLineHeight()): for Qt's
// layout the place between the letters of two lines is in no line. A press there, a fifth of all
// of them, is at the begin of the lower line, whatever its x, and so is what iOS is told for a
// handle of the selection that is dragged (Qt 6.11.3: qtextdocumentlayout.cpp:792-839). Here the
// line is looked for first and the place in it then, as the source does (Skia's ParagraphImpl.cpp,
// getGlyphPositionAtCoordinate()).
//
// Line n begins at n times the height. The baseline in it is that of the document's font, also
// where letters come from another, higher one. A change lays out the blocks it touches and moves
// the ones below if there are more or fewer lines.
//
// What a document with it does not do: tables, lists, images, margins, pages and block formats
// are not looked at, and draw() draws nothing, since Qt Quick draws the lines by itself.
// QTextDocument::idealWidth(), which is TextEdit's contentWidth, asks Qt's own layout only and is
// the width the text is wrapped at here; longestLine() is what it would be.
class LineLayout : public QAbstractTextDocumentLayout
{
    Q_OBJECT

public:
    LineLayout(QTextDocument *document, qreal lineHeight);

    // The document is to be laid out anew afterwards (QTextDocument::markContentsDirty())
    void setLineHeight(qreal lineHeight) { m_lineHeight = lineHeight; }
    // The style the document's font is from, where it is one: when its multiple is lineHeight,
    // a font of the style's size has the style's line, the multiple of the scaled size before
    // it was rounded (TextStyle::pixelLineHeightFor(), decision 0026). With native lines a
    // multiple of any style of the text theme has the font's own line (decision 0030). The
    // document is to be laid out anew afterwards.
    void setTextStyle(const TextStyle &style) { m_style = style; }

    // In pixels, whole ones, at the document's font
    qreal pixelLineHeight() const { return m_height; }
    // Of the first line, from the top
    qreal baseline() const { return m_baseline; }
    int lineCount() const { return m_lineCount; }
    // The width of the longest line, without the spaces at its end
    qreal longestLine() const;
    // What longestLine() would be without a wrap: the text is laid out once more for it
    qreal naturalWidth() const;

    void draw(QPainter *painter, const PaintContext &context) override;
    int hitTest(const QPointF &point, Qt::HitTestAccuracy accuracy) const override;
    int pageCount() const override;
    QSizeF documentSize() const override;
    QRectF frameBoundingRect(QTextFrame *frame) const override;
    QRectF blockBoundingRect(const QTextBlock &block) const override;

protected:
    void documentChanged(int from, int charsRemoved, int charsAdded) override;

private:
    int firstLineOf(const QTextBlock &block) const;
    void layOut(const QTextBlock &block) const;

    qreal m_lineHeight;
    TextStyle m_style;
    // of the document's font
    qreal m_height = 0;
    qreal m_baseline = 0;
    int m_lineCount = 1;
    int m_blockCount = 0;
};

} // namespace Material3
