// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): whether the
// clipboard has something to paste, and when a text asks (ClipboardStatusNotifier,
// widgets/text_selection.dart:3793-3866; widgets/editable_text.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QPointer>

QT_BEGIN_NAMESPACE
class QQuickItem;
QT_END_NAMESPACE

namespace Material3 {

// Whether the clipboard has a text to paste into an editor, for the Paste button of the style's
// toolbar of a selection (TextSelectionHandles.qml). It is the inside of the text fields and not
// an interface for apps. It asks only for the style's controls: the handles give it an editor
// only with Theme.StyleControls, and without an editor update() asks nothing, also not when the
// clipboard changes or the app becomes active.
//
// The source asks the platform whether its clipboard has strings (Clipboard.hasStrings, which
// iOS answers with UIPasteboard.hasStrings and Android with the clip's description) at its own
// moments, and keeps the answer between
// them (widgets/text_selection.dart:3800-3834): when a text begins to listen
// (:3836-3843), after Copy and Cut (widgets/editable_text.dart:2797, :2824), when the toolbar
// shows (:5185-5202) and when the app becomes active again (text_selection.dart:3851-3862).
// update() is that question; the text fields' handles call it at those moments, and this object
// at the last one. It asks when the clipboard tells that it has changed, too, as Qt's own
// canPaste does (Qt 6.11.3: qquicktextinput.cpp:2895-2896, qquicktextedit.cpp:2815).
//
// On iOS the answer is UIPasteboard.hasStrings, asked through the Objective-C runtime in C++
// (clipboardstatus.cpp), the style's only code that talks to iOS directly: it never brings up
// iOS's question whether the app may paste, which reading the pasteboard's text does, and it does
// not need the clipboard's signals, which an app may block for that reason (the gallery does, for
// QTBUG-149610). On Android the answer is whether ClipboardManager has a primary clip whose
// description has a text type, as the source's engine asks (clipboardstatus.cpp), through Qt's
// JNI classes: the description, never the clip, which Android 12 and later tell the user of, and
// nothing asks Qt's mimeData(), which reads the clip's text and HTML whenever it has them
// (qandroidplatformclipboard.cpp:41-70). Should anything fail there, nothing is pasteable.
// Elsewhere, and on iOS should UIKit not answer, the answer is Qt's canPaste of the
// editor by Qt's own rule, read anew through public API: Qt keeps its canPaste until the
// clipboard's signal, so with the signals blocked it would never change (qquicktextinput.cpp:
// 2569-2582, :3002-3018; qquicktextedit.cpp:2708-2716, :3329). The editor's read-only state is
// also the toolbar's own condition (TextSelectionHandles.qml), as in the source
// (editable_text.dart:2669).
//
// That answer asks the clipboard's formats only (hasText, hasHtml, hasFormat), never its content
// (text, html, data): macOS asks the user when an app reads the pasteboard's content. Qt reads
// there the pasteboard's types for the formats and its data only for the content
// (qmacclipboard.mm:242-250, :306-377, :379-447). So Paste is offered for a text format whose
// text is empty, where Qt's TextInput asks for a text that is not empty (qquicktextinput.cpp:
// 2573-2578), which reads it; the source asks hasStrings, which is a question for the format too.
class ClipboardStatus : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQuickItem *editor READ editor WRITE setEditor NOTIFY editorChanged FINAL)
    Q_PROPERTY(bool pasteable READ pasteable NOTIFY pasteableChanged FINAL)
    QML_ELEMENT

public:
    explicit ClipboardStatus(QObject *parent = nullptr);

    // The TextInput or TextEdit that would paste
    QQuickItem *editor() const { return m_editor; }
    void setEditor(QQuickItem *editor);

    // The last answer
    bool pasteable() const { return m_pasteable; }

    // Asks again (ClipboardStatusNotifier.update)
    Q_INVOKABLE void update();

signals:
    void editorChanged();
    void pasteableChanged();

private:
    QPointer<QQuickItem> m_editor;
    bool m_pasteable = false;
};

} // namespace Material3
