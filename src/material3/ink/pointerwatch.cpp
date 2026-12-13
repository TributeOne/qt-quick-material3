// SPDX-License-Identifier: BSD-3-Clause
#include "pointerwatch.h"

#include <QtGui/QMouseEvent>
#include <QtGui/QPointingDevice>
#include <QtCore/QCoreApplication>

namespace Material3 {

PointerWatch::PointerWatch(QObject *parent) : QObject(parent)
{
    if (QCoreApplication *application = QCoreApplication::instance())
        application->installEventFilter(this);
}

bool PointerWatch::eventFilter(QObject *watched, QEvent *event)
{
    // every event of the application comes by: the type is asked first
    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
        // a touch pad that tells of its touches moves a mouse
        if (watched->isWindowType()
            && static_cast<QTouchEvent *>(event)->deviceType()
                    == QInputDevice::DeviceType::TouchScreen) {
            setFinger(true);
        }
        break;
    case QEvent::MouseMove:
    case QEvent::MouseButtonPress:
        if (watched->isWindowType()
            && static_cast<QMouseEvent *>(event)->source() == Qt::MouseEventNotSynthesized) {
            setFinger(false);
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

} // namespace Material3
