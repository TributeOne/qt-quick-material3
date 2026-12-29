// SPDX-License-Identifier: BSD-3-Clause
#include "pointerwatch.h"

#include <QtGui/QMouseEvent>
#include <QtGui/QPointingDevice>
#include <QtCore/QCoreApplication>

namespace Material3 {

PointerWatch::PointerWatch(QObject *parent)
    : PointerWatch(QOperatingSystemVersion::currentType(), parent)
{
}

PointerWatch::PointerWatch(QOperatingSystemVersion::OSType system, QObject *parent)
    : QObject(parent), m_showsFocus(showsFocusAtFirst(system))
{
    if (QCoreApplication *application = QCoreApplication::instance())
        application->installEventFilter(this);
}

bool PointerWatch::showsFocusAtFirst(QOperatingSystemVersion::OSType system)
{
    return system != QOperatingSystemVersion::Android && system != QOperatingSystemVersion::IOS;
}

bool PointerWatch::eventFilter(QObject *watched, QEvent *event)
{
    // every event of the application comes by: the type is asked first
    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
    case QEvent::TouchCancel:
        // a touch pad that tells of its touches moves a mouse
        if (watched->isWindowType()
            && static_cast<QTouchEvent *>(event)->deviceType()
                    == QInputDevice::DeviceType::TouchScreen) {
            if (event->type() == QEvent::TouchBegin || event->type() == QEvent::TouchUpdate)
                setFinger(true);
            m_focusDecided = true;
            setShowsFocus(false);
        }
        break;
    case QEvent::TabletMove:
    case QEvent::TabletPress:
    case QEvent::TabletRelease:
        if (watched->isWindowType()) {
            m_focusDecided = true;
            setShowsFocus(false);
        }
        break;
    case QEvent::ShortcutOverride: // a key that a shortcut takes is not pressed for the window
    case QEvent::KeyPress:
    case QEvent::KeyRelease:
        if (static_cast<QKeyEvent *>(event)->key() != Qt::Key_Back) {
            m_focusDecided = true;
            setShowsFocus(true);
        }
        break;
    case QEvent::MouseMove:
    case QEvent::MouseButtonPress:
        if (watched->isWindowType()
            && static_cast<QMouseEvent *>(event)->source() == Qt::MouseEventNotSynthesized) {
            setFinger(false);
            if (!m_focusDecided)
                setShowsFocus(true);
        }
        break;
    default:
        break;
    }
    return false;
}

void PointerWatch::setFinger(bool finger)
{
    if (m_finger == finger)
        return;
    m_finger = finger;
    emit fingerChanged();
}

void PointerWatch::setShowsFocus(bool shows)
{
    if (m_showsFocus == shows)
        return;
    m_showsFocus = shows;
    emit showsFocusChanged();
}

} // namespace Material3
