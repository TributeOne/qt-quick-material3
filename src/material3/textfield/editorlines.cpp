// SPDX-License-Identifier: BSD-3-Clause
#include "textfield/editorlines.h"

#include <QtQuick/QQuickTextDocument>
#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethodEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QPointingDevice>
#include <QtGui/QStyleHints>
#include <QtGui/QTextBlock>
#include <QtGui/QTextDocument>
#include <QtGui/QTextLayout>

#include <algorithm>
#include <cmath>

namespace Material3 {

static bool isMouse(const QMouseEvent *event)
{
    const QInputDevice::DeviceType type = event->pointingDevice()->type();
    return type == QInputDevice::DeviceType::Mouse || type == QInputDevice::DeviceType::TouchPad;
}

EditorLines::EditorLines(QObject *parent) : QObject(parent) { }

void EditorLines::setEditor(QQuickItem *editor)
{
    if (m_editor == editor)
        return;
    if (m_editor) {
        m_editor->removeEventFilter(this);
        disconnect(m_editor, nullptr, this, nullptr);
    }
    m_editor = editor;
    m_document = nullptr;
    m_layout = nullptr;
    m_placed = -1;
    if (editor) {
        if (auto *document = editor->property("textDocument").value<QQuickTextDocument *>())
            m_document = document->textDocument();
        editor->installEventFilter(this);
        editor->setKeepMouseGrab(false);
        // by name, since the class is private
        connect(editor, SIGNAL(textChanged()), this, SLOT(textChanged()));
        connect(editor, SIGNAL(cursorPositionChanged()), this, SLOT(cursorPositionChanged()));
        // the layout itself would tell of it in the middle of a change. The last one is told when
        // something has been composed.
        connect(editor, SIGNAL(textChanged()), this, SLOT(countLines()));
        connect(editor, SIGNAL(contentSizeChanged()), this, SLOT(countLines()));
        connect(editor, SIGNAL(cursorRectangleChanged()), this, SLOT(countLines()));
    }
    install();
    emit editorChanged();
}

void EditorLines::setLineHeight(qreal height)
{
    if (m_lineHeight == height)
        return;
    m_lineHeight = height;
    if (m_layout && height > 0) {
        m_layout->setLineHeight(height);
        relayOut();
    } else {
        install();
    }
    emit lineHeightChanged();
}

void EditorLines::setTextStyle(const TextStyle &style)
{
    if (m_style == style)
        return;
    m_style = style;
    if (m_layout) {
        m_layout->setTextStyle(style);
        relayOut();
    }
    emit textStyleChanged();
}

void EditorLines::relayOut()
{
    m_document->markContentsDirty(0, m_document->characterCount());
    // the editor hears only of changes of the text
    emit m_document->contentsChanged();
}

void EditorLines::setHasElement(bool element)
{
    if (m_hasElement == element)
        return;
    m_hasElement = element;
    emit hasElementChanged();
}

void EditorLines::install()
{
    if (!m_document || m_lineHeight <= 0)
        return;
    m_layout = new LineLayout(m_document, m_lineHeight);
    m_layout->setTextStyle(m_style);
    m_document->setDocumentLayout(m_layout);
}

void EditorLines::textChanged()
{
    // undo is off only while a program sets the text (Qt 6.11.3: qquicktextcontrol.cpp,
    // setContent())
    if (!m_document || m_document->isUndoRedoEnabled())
        return;
    m_placed = m_editor->property("length").toInt();
    m_editor->setProperty("cursorPosition", m_placed);
}

void EditorLines::cursorPositionChanged()
{
    const int position = m_editor->property("cursorPosition").toInt();
    // told once more when the text has been set
    if (position == m_placed)
        return;
    m_placed = -1;
    emit cursorMoved();
}

void EditorLines::countLines()
{
    const int count = m_layout ? m_layout->lineCount() : 1;
    if (m_lineCount == count)
        return;
    m_lineCount = count;
    emit lineCountChanged();
}

int EditorLines::lineAt(const QRectF &rectangle) const
{
    const qreal height = m_layout ? m_layout->pixelLineHeight() : 0;
    return height > 0 ? int(std::floor(rectangle.center().y() / height)) : 0;
}

// The line of the layout a position is on, and where its block begins
static QTextLine lineOf(const QTextDocument *document, int position, int *blockPosition)
{
    const QTextBlock block = document ? document->findBlock(position) : QTextBlock();
    if (!block.isValid() || !block.layout())
        return QTextLine();
    *blockPosition = block.position();
    return block.layout()->lineForTextPosition(position - block.position());
}

int EditorLines::lineStart(int position) const
{
    int blockPosition = 0;
    const QTextLine line = lineOf(m_document, position, &blockPosition);
    return line.isValid() ? blockPosition + line.textStart() : position;
}

qreal EditorLines::lineExtent(int position) const
{
    int blockPosition = 0;
    const QTextLine line = lineOf(m_document, position, &blockPosition);
    if (!line.isValid())
        return 0;
    return line.cursorToX(line.textStart() + line.textLength()) - line.cursorToX(line.textStart());
}

qreal EditorLines::longestLine() const
{
    return m_layout ? m_layout->longestLine() : 0;
}

qreal EditorLines::naturalWidth() const
{
    return m_layout ? m_layout->naturalWidth() : 0;
}

bool EditorLines::rightToLeft() const
{
    return m_document && m_document->firstBlock().textDirection() == Qt::RightToLeft;
}

qreal EditorLines::firstBaseline() const
{
    return m_layout ? m_layout->baseline() : 0;
}

bool EditorLines::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != m_editor)
        return false;
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick: {
        const auto *mouse = static_cast<QMouseEvent *>(event);
        m_pressed = mouse->button() == Qt::LeftButton && isMouse(mouse);
        m_pressPosition = mouse->position();
        // as the TextEdit sets it, which hears of the press only later
        m_editor->setKeepMouseGrab(isMouse(mouse) && m_editor->property("selectByMouse").toBool());
        break;
    }
    case QEvent::MouseButtonRelease:
        m_pressed = false;
        m_editor->setKeepMouseGrab(false);
        break;
    case QEvent::MouseMove:
        if (m_pressed)
            startDrag(static_cast<QMouseEvent *>(event));
        break;
    case QEvent::InputMethodQuery: {
        auto *query = static_cast<QInputMethodQueryEvent *>(event);
        if (m_asking || !query->queries().testFlag(Qt::ImInputItemClipRectangle))
            break;
        answer(query);
        return true;
    }
    default:
        break;
    }
    return false;
}

// With what the editor says itself, and a clip rectangle that has room for the handles
void EditorLines::answer(QInputMethodQueryEvent *query)
{
    QInputMethodQueryEvent own(query->queries() | Qt::ImCursorRectangle | Qt::ImAnchorRectangle);
    m_asking = true;
    QCoreApplication::sendEvent(m_editor, &own);
    m_asking = false;
    for (int bit = 0; bit < 32; ++bit) {
        const auto property = Qt::InputMethodQuery(1u << bit);
        if (query->queries().testFlag(property))
            query->setValue(property, own.value(property));
    }
    // none while the editor is not seen
    const QRectF seen = own.value(Qt::ImInputItemClipRectangle).toRectF();
    if (!seen.isEmpty()) {
        // the knob of the begin is above its line and that of the end below it; one that is
        // scrolled out of view has no room, or it would stay beside the field
        const qreal one = own.value(Qt::ImAnchorRectangle).toRectF().center().y();
        const qreal other = own.value(Qt::ImCursorRectangle).toRectF().center().y();
        query->setValue(Qt::ImInputItemClipRectangle,
                        seen.adjusted(-7, std::min(one, other) >= seen.top() ? -15 : 0, 7,
                                      std::max(one, other) <= seen.bottom() ? 15 : 0));
    }
    query->setAccepted(own.isAccepted());
}

void EditorLines::startDrag(const QMouseEvent *event)
{
    const qreal distance = QGuiApplication::styleHints()->startDragDistance();
    const QPointF way = event->position() - m_pressPosition;
    const bool sideways = std::abs(way.x()) > distance;
    if (!sideways && std::abs(way.y()) <= distance)
        return;
    m_pressed = false;
    if (sideways)
        return;
    QMouseEvent besides(QEvent::MouseMove, m_pressPosition + QPointF(distance + 1, 0),
                        event->scenePosition(), event->globalPosition(), event->button(),
                        event->buttons(), event->modifiers(), event->pointingDevice());
    besides.setTimestamp(event->timestamp());
    QCoreApplication::sendEvent(m_editor, &besides);
}

} // namespace Material3
