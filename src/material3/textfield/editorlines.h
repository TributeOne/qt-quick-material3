// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include "textfield/linelayout.h"
#include "typography/textstyle.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QObject>
#include <QtCore/QPointF>
#include <QtCore/QPointer>
#include <QtCore/QRectF>

QT_BEGIN_NAMESPACE
class QInputMethodQueryEvent;
class QMouseEvent;
class QTextDocument;
QT_END_NAMESPACE

namespace Material3 {

// What the editor of a MultilineTextField and a SelectableText, a TextArea of plain text, have
// otherwise than Qt's. It is their inside and not an interface for apps.
//
// - Its lines have the height of the style (LineLayout). The layout goes into the document before
//   the editor has its text, since a TextEdit does not hear of a new one; another line height
//   later is told to the one that is there.
// - After a program has set a text the cursor is at its end, as in a TextInput. In the source it
//   has no place until the focus comes, and is at the end then (flutter 3.47.9:
//   widgets/editable_text.dart:4976-4979).
// - A drag of the mouse straight up or down selects. A TextArea holds a press back until the mouse
//   has gone sideways: it asks for the way in x alone (Qt 6.11.3: qquickpresshandler.cpp:43,
//   mouseMoveEvent()). So a mouse that has gone far enough in y is told to the editor once with a
//   way in x before. No event is changed, and no finger's is added. It can go when Qt asks for the
//   way in y as well.
// - A finger scrolls from the first time on. A Flickable asks at the press whether what lies there
//   keeps a drag for itself (Qt 6.11.3: qquickflickable.cpp:3043), and a TextEdit says so from the
//   begin and after each press of a mouse, until it has seen one of a finger (qquicktextedit.cpp:
//   2137, :2802). Here it says so only while a mouse is pressed.
// - The handles of a selection on iOS are whole. Qt draws them in a layer that ends at the input's
//   clip rectangle, and makes that larger by the knobs for an input of one line only (Qt 6.11.3:
//   qiostextinputoverlay.mm:868-873). So the editor answers with one that is larger already, by
//   the same numbers, at the top and the bottom where the selection ends in view.
// - lineCount counts what is composed too. A TextEdit that has no text yet reports one line for it,
//   however long it is (Qt 6.11.3: qquicktextedit.cpp:3053).
class EditorLines : public QObject
{
    Q_OBJECT
    // The TextArea. It is named once, before its text is set
    Q_PROPERTY(QQuickItem *editor READ editor WRITE setEditor NOTIFY editorChanged FINAL)
    // The source's height of the style, the multiple of the font's size. Named before editor
    Q_PROPERTY(qreal lineHeight READ lineHeight WRITE setLineHeight NOTIFY lineHeightChanged FINAL)
    // The style of the text theme the editor's font is from, where it is one: when lineHeight is
    // its multiple, a font of its size has its line (LineLayout::setTextStyle())
    Q_PROPERTY(Material3::TextStyle textStyle READ textStyle WRITE setTextStyle NOTIFY
                       textStyleChanged FINAL)
    // How many lines there are, one at least
    Q_PROPERTY(int lineCount READ lineCount NOTIFY lineCountChanged FINAL)
    // Whether an EditorElement stands for the editor, as on iOS: the editor is as high as its whole
    // text, and iOS is told that as the element's frame. Elsewhere the editor is the element, which
    // tells of each change of the text. Written by tests only.
    Q_PROPERTY(bool hasElement READ hasElement WRITE setHasElement NOTIFY hasElementChanged FINAL)
    QML_ELEMENT

public:
    explicit EditorLines(QObject *parent = nullptr);

    QQuickItem *editor() const { return m_editor; }
    void setEditor(QQuickItem *editor);

    qreal lineHeight() const { return m_lineHeight; }
    void setLineHeight(qreal height);

    TextStyle textStyle() const { return m_style; }
    void setTextStyle(const TextStyle &style);

    int lineCount() const { return m_lineCount; }

    bool hasElement() const { return m_hasElement; }
    void setHasElement(bool element);

    // The line, counted from 0, that a rectangle of the editor (cursorRectangle,
    // positionToRectangle()) is in. Its middle is asked: letters of a higher font reach out of
    // their line.
    Q_INVOKABLE int lineAt(const QRectF &rectangle) const;
    // The first position of the line a position is on, and how far the caret at that line's
    // end is from the caret at its start: after the last letter, and after a space the line
    // wraps at, where the editor has the position of that end on the next line; negative in a
    // line from right to left. The source asks for that end with the affinity upstream
    // (flutter: widgets/text_selection.dart:660-676).
    Q_INVOKABLE int lineStart(int position) const;
    Q_INVOKABLE qreal lineExtent(int position) const;
    // The width of the longest line, which the editor's contentWidth does not tell (LineLayout)
    Q_INVOKABLE qreal longestLine() const;
    // What that would be without a wrap. The text is laid out once more for it.
    Q_INVOKABLE qreal naturalWidth() const;
    // Whether the text is written from right to left, as its first paragraph is. The side its lines
    // are at does not tell: that is the layout's
    Q_INVOKABLE bool rightToLeft() const;
    // The baseline of the first line, from the top of the text
    Q_INVOKABLE qreal firstBaseline() const;

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void editorChanged();
    void lineHeightChanged();
    void textStyleChanged();
    void lineCountChanged();
    void hasElementChanged();
    // The cursor has moved, but not because a program set a text
    void cursorMoved();

private slots:
    // connected by name: the signals are those of Qt's private classes
    void textChanged();
    void cursorPositionChanged();
    void countLines();

private:
    void install();
    // lays the document out anew with the layout's new line
    void relayOut();
    void startDrag(const QMouseEvent *event);
    void answer(QInputMethodQueryEvent *query);

    QPointer<QQuickItem> m_editor;
    QPointer<QTextDocument> m_document;
    QPointer<LineLayout> m_layout;
    qreal m_lineHeight = 0;
    TextStyle m_style;
    int m_lineCount = 1;
    // where the cursor was put after a program had set a text, or -1
    int m_placed = -1;
    // the press of a mouse that has not become a drag yet
    bool m_pressed = false;
    QPointF m_pressPosition;
    // the editor is asked by answer()
    bool m_asking = false;
#ifdef Q_OS_IOS
    bool m_hasElement = true;
#else
    bool m_hasElement = false;
#endif
};

} // namespace Material3
