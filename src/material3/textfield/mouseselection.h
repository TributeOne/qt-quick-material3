// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): what a mouse
// does to the selection of a text on macOS (widgets/text_selection.dart,
// TextSelectionGestureDetectorBuilder).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QPointF>

QT_BEGIN_NAMESPACE
class QQuickItem;
QT_END_NAMESPACE

namespace Material3 {

// The mouse on a text editor (a TextInput or a TextEdit) as TextSelectionHandles needs to see
// it on macOS: the inside of TextSelectionHandles and not for apps. Qt's editor does the
// selection of a mouse itself (a click, a double click, a triple click, a drag); this reads the
// editor's mouse events before it does, takes none, and says what the source does otherwise:
// - a press with Shift, with the selection before Qt changes it (shiftPressed()), for the
//   selection from its anchor, from the start of the text in a field without the focus
//   (native, measured on macOS against NSTextField; the source's text_selection.dart:2508-2518
//   expands from the farther end);
// - a double click: the drag that goes on from it selects word by word, which Qt does with the
//   editor's mouseSelectionMode, set here until the button is up (text_selection.dart:
//   3184-3200);
// - a drag of the primary button and its end, in the scene (dragged(), dragEnded()), for the
//   scrolling at the field's edge.
class MouseSelection : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *editor READ editor WRITE setEditor NOTIFY editorChanged FINAL)
    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY enabledChanged FINAL)
    Q_PROPERTY(bool dragging READ dragging NOTIFY draggingChanged FINAL)
    QML_ELEMENT

public:
    explicit MouseSelection(QObject *parent = nullptr);
    ~MouseSelection() override;

    QQuickItem *editor() const { return m_editor; }
    void setEditor(QQuickItem *editor);

    bool isEnabled() const { return m_enabled; }
    void setEnabled(bool enabled);

    bool dragging() const { return m_dragging; }

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void editorChanged();
    void enabledChanged();
    void draggingChanged();
    // A press with Shift at a place of the editor, and the selection before it: its ends, the
    // cursor's end, and whether the editor had the focus
    void shiftPressed(QPointF position, int selectionStart, int selectionEnd, int cursor,
                      bool focused);
    // The primary button moved while down, to a place of the scene, and it is up
    void dragged(QPointF scenePosition);
    void dragEnded();

private:
    void setDragging(bool dragging);
    void restoreMode();

    QPointer<QQuickItem> m_editor;
    bool m_enabled = false;
    bool m_down = false;
    bool m_dragging = false;
    // the editor's mouseSelectionMode before a double click changed it, -1 for none
    int m_savedMode = -1;
};

} // namespace Material3
