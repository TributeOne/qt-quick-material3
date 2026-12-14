// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtQml/QQmlParserStatus>
#include <QtCore/QObject>
#include <QtCore/QPointer>

QT_BEGIN_NAMESPACE
class QQuickItem;
class QQuickWindow;
QT_END_NAMESPACE

namespace Material3 {

// Draws once, in the first picture of a window, in every way in which the style draws.
//
// The first time something is drawn in a new way, the graphics API builds a pipeline from the
// source of its shaders, in the middle of that picture: with Metal on a Mac some 20 to 80 ms for
// each. Without this type the app answers that much later at its first press, its first dialog, its
// first text field. With it all of them are built in the first picture, which the user waits for
// anyway. The system keeps what it has built, so a later start of the app pays only for asking.
//
//   ApplicationWindow {
//       ShaderWarmup { }
//   }
//
// One for an app, directly in the window that it shows first, also when that is empty at first, and
// not in a page or a Loader: it holds up the picture that it comes with, and on iOS the launch screen
// stands until the window's first one is there (Qt 6.11.3: the window's expose event is handled at
// once and waits for the picture, qioseventdispatcher.mm:486, qsgthreadedrenderloop.cpp:566-571). What
// it draws lies outside of the window and below everything, has no part in focus, pointer or
// accessibility, and is gone after that picture; only this object stays. A window that is not shown
// yet is waited for. On the software renderer, which has no shaders, nothing is made.
//
// It knows the ways of the style only. What an app draws in ways of its own (a ShaderEffect, a
// turned clip, images) is the app's to draw once.
class ShaderWarmup : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    QML_ELEMENT
    Q_INTERFACES(QQmlParserStatus)

public:
    explicit ShaderWarmup(QObject *parent = nullptr);
    ~ShaderWarmup() override;

    void classBegin() override { }
    void componentComplete() override;

private:
    void begin(QQuickWindow *window);

    QPointer<QQuickItem> m_ways;
    bool m_begun = false;
};

} // namespace Material3
