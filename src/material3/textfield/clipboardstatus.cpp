// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter), see
// clipboardstatus.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "textfield/clipboardstatus.h"

#include <QtQuick/QQuickItem>
#include <QtGui/QClipboard>
#include <QtGui/QGuiApplication>
#include <QtCore/QMimeData>

#ifdef Q_OS_IOS
#  include <objc/message.h>
#  include <objc/runtime.h>
#endif
#ifdef Q_OS_ANDROID
#  include <QtCore/QJniEnvironment>
#  include <QtCore/QJniObject>
#  include <QtCore/qcoreapplication_platform.h>
#endif

namespace Material3 {

namespace {

#ifndef Q_OS_ANDROID
// Qt's canPaste of the editor, read anew, by Qt's own rule but for the formats only: the editor
// can be edited and the clipboard has a format of what it would insert. Only the formats are
// asked, never the content (text(), html(), data()), see the header.
bool qtCanPaste(const QQuickItem *editor)
{
#if QT_CONFIG(clipboard)
    if (!editor || editor->property("readOnly").toBool())
        return false;
    const QMimeData *mimeData = QGuiApplication::clipboard()->mimeData();
    if (!mimeData)
        return false;
    // Only a TextEdit has a text format
    const QVariant format = editor->property("textFormat");
    if (!format.isValid()) {
        // TextInput: a text; Qt also asks that it is not empty (Qt 6.11.3:
        // qquicktextinput.cpp:2573-2578), which reads it
        return mimeData->hasText();
    }
    // TextEdit: what its text control inserts (qquicktextcontrol.cpp:1638-1648, :1678-1688),
    // rich text unless the format is plain (qquicktextedit.cpp:615, :2800)
    if (format.toInt() != Qt::PlainText) {
        return mimeData->hasText() || mimeData->hasHtml()
                || mimeData->hasFormat(QStringLiteral("application/x-qrichtext"))
                || mimeData->hasFormat(QStringLiteral("application/x-qt-richtext"));
    }
    return mimeData->hasText();
#else
    Q_UNUSED(editor);
    return false;
#endif
}
#endif

#ifdef Q_OS_IOS
// UIPasteboard.generalPasteboard.hasStrings, through the Objective-C runtime: the style is
// C++ only, as an Objective-C file would make every app that links it enable that language on
// iOS (CMake 4.4 and below, policy CMP0220). Each message is sent through objc_msgSend cast to
// the exact type of the method; on arm64 a call through its variadic declaration is undefined.
// UIKit is linked on iOS (part.cmake), so the class is there; *answered is false if anything is
// missing.
bool pasteboardHasStrings(bool *answered)
{
    *answered = false;
    Class pasteboardClass = objc_getClass("UIPasteboard");
    if (!pasteboardClass)
        return false;
    SEL general = sel_registerName("generalPasteboard");
    SEL hasStrings = sel_registerName("hasStrings");
    if (!class_getClassMethod(pasteboardClass, general)
        || !class_respondsToSelector(pasteboardClass, hasStrings)) {
        return false;
    }
    id pasteboard = reinterpret_cast<id (*)(Class, SEL)>(objc_msgSend)(pasteboardClass, general);
    if (!pasteboard)
        return false;
    *answered = true;
    return reinterpret_cast<BOOL (*)(id, SEL)>(objc_msgSend)(pasteboard, hasStrings);
}
#endif

#ifdef Q_OS_ANDROID
// Whether a pending Java exception was cleared: then the answer is "not pasteable"
bool javaFailed()
{
    QJniEnvironment env;
    return env.checkAndClearExceptions(QJniEnvironment::OutputMode::Silent);
}

// Whether the clip has a text, asked as the source's engine asks: of ClipboardManager's
// hasPrimaryClip and the MIME types of getPrimaryClipDescription, never of the clip itself,
// which Android 12 and later tell the user of (flutter: engine/src/flutter/shell/platform/
// android/io/flutter/plugin/platform/PlatformPlugin.java:700-713). Qt asks getSystemService
// from its own thread too (Qt 6.11.3: QtClipboardManager.java:80-99). Whatever fails answers
// false.
bool clipDescriptionHasText()
{
    const QJniObject context = QNativeInterface::QAndroidApplication::context();
    if (!context.isValid())
        return false;
    // Context.CLIPBOARD_SERVICE
    const QJniObject serviceName = QJniObject::fromString(QStringLiteral("clipboard"));
    const QJniObject clipboard = context.callObjectMethod(
            "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;",
            serviceName.object<jstring>());
    if (javaFailed() || !clipboard.isValid())
        return false;
    const bool hasClip = clipboard.callMethod<jboolean>("hasPrimaryClip", "()Z");
    if (javaFailed() || !hasClip)
        return false;
    const QJniObject description = clipboard.callObjectMethod(
            "getPrimaryClipDescription", "()Landroid/content/ClipDescription;");
    // null without the input focus
    if (javaFailed() || !description.isValid())
        return false;
    const QJniObject textTypes = QJniObject::fromString(QStringLiteral("text/*"));
    const bool hasText = description.callMethod<jboolean>(
            "hasMimeType", "(Ljava/lang/String;)Z", textTypes.object<jstring>());
    if (javaFailed())
        return false;
    return hasText;
}
#endif

} // namespace

ClipboardStatus::ClipboardStatus(QObject *parent) : QObject(parent)
{
#if QT_CONFIG(clipboard)
    // Qt's own moment (see the header); nothing comes while an app blocks the signals
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this,
            &ClipboardStatus::update);
#endif
    // the app is active again (flutter: widgets/text_selection.dart:3851-3862)
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this,
            [this](Qt::ApplicationState state) {
                if (state == Qt::ApplicationActive)
                    update();
            });
}

void ClipboardStatus::setEditor(QQuickItem *editor)
{
    if (m_editor == editor)
        return;
    m_editor = editor;
    emit editorChanged();
    // a text that begins to listen asks (text_selection.dart:3836-3843)
    update();
}

void ClipboardStatus::update()
{
    // without an editor nothing is asked, the platform's controls need no answer
    bool pasteable = false;
    if (m_editor) {
#if defined(Q_OS_IOS)
        bool answered = false;
        pasteable = pasteboardHasStrings(&answered);
        if (!answered)
            pasteable = qtCanPaste(m_editor);
#elif defined(Q_OS_ANDROID)
        pasteable = clipDescriptionHasText();
#else
        pasteable = qtCanPaste(m_editor);
#endif
    }
    if (m_pasteable == pasteable)
        return;
    m_pasteable = pasteable;
    emit pasteableChanged();
}

} // namespace Material3
