// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter), see
// viewinsets.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "viewinsets.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QInputMethod>
#include <QtGui/QScreen>
#include <QtGui/QWindow>

namespace Material3 {

ViewInsets::ViewInsets(QObject *parent)
    : QObject(parent)
{
    QInputMethod *inputMethod = QGuiApplication::inputMethod();
    connect(inputMethod, &QInputMethod::visibleChanged, this, &ViewInsets::update);
    connect(inputMethod, &QInputMethod::keyboardRectangleChanged, this, &ViewInsets::update);
    connect(qGuiApp, &QGuiApplication::focusWindowChanged, this, &ViewInsets::watchWindow);
    watchWindow(QGuiApplication::focusWindow());
}

qreal ViewInsets::keyboardInset(bool visible, qreal keyboardHeight, const QRectF &window,
                                const QRectF &screen)
{
    if (!visible || keyboardHeight <= 0)
        return 0;
    // The height of the intersection of the keyboard's frame with the view
    // (FlutterKeyboardInsetManager.mm:237-238), the frame being the lowest keyboardHeight
    // of the screen
    const qreal keyboardTop = screen.bottom() - keyboardHeight;
    const qreal covered = qMin(window.bottom(), screen.bottom()) - qMax(window.top(), keyboardTop);
    return qBound(0.0, covered, window.height());
}

void ViewInsets::watchWindow(QWindow *window)
{
    for (const QMetaObject::Connection &connection : std::as_const(m_windowConnections))
        disconnect(connection);
    m_windowConnections.clear();
    m_window = window;
    if (window) {
        // where the window lies on its screen decides how much of it the keyboard covers
        m_windowConnections = {
            connect(window, &QWindow::yChanged, this, &ViewInsets::update),
            connect(window, &QWindow::heightChanged, this, &ViewInsets::update),
            connect(window, &QWindow::screenChanged, this, &ViewInsets::update),
        };
    }
    update();
}

void ViewInsets::update()
{
    const QInputMethod *inputMethod = QGuiApplication::inputMethod();
    if (!m_window || !m_window->screen()) {
        setMeasured(0);
        return;
    }
    setMeasured(keyboardInset(inputMethod->isVisible(), inputMethod->keyboardRectangle().height(),
                              QRectF(m_window->geometry()),
                              QRectF(m_window->screen()->geometry())));
}

void ViewInsets::setBottom(qreal bottom)
{
    const qreal before = this->bottom();
    m_assigned = true;
    m_assignedBottom = bottom;
    if (this->bottom() != before)
        emit bottomChanged();
}

void ViewInsets::resetBottom()
{
    const qreal before = bottom();
    m_assigned = false;
    if (bottom() != before)
        emit bottomChanged();
}

void ViewInsets::setMeasured(qreal bottom)
{
    if (m_measuredBottom == bottom)
        return;
    m_measuredBottom = bottom;
    if (!m_assigned)
        emit bottomChanged();
}

} // namespace Material3
