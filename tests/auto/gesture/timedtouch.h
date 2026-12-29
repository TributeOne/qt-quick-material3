// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtCore/QCoreApplication>
#include <QtCore/QList>
#include <QtCore/QPointF>
#include <QtGui/QEventPoint>
#include <QtGui/QPointingDevice>
#include <QtGui/QWheelEvent>
#include <QtGui/QWindow>
#include <QtGui/qpa/qwindowsysteminterface.h>
#include <QtTest/QTest>

// Touches at the times a test gives and on parts of a pixel, the platform's way; QTest has
// neither. A test that includes this links Qt6::GuiPrivate (CMakeLists.txt). And two fingers on a
// touchpad, as Qt's macOS plugin tells of them.

struct TimedFinger
{
    QEventPoint::State state;
    // its place in the window
    QPointF at;
    int id = 0;
};

inline QPointingDevice *timedTouchDevice()
{
    static QPointingDevice *device = QTest::createTouchDevice();
    return device;
}

inline void touchAt(QWindow *window, ulong time, const QList<TimedFinger> &fingers)
{
    QList<QWindowSystemInterface::TouchPoint> points;
    for (const TimedFinger &finger : fingers) {
        QWindowSystemInterface::TouchPoint point;
        point.id = finger.id;
        point.state = finger.state;
        point.pressure = finger.state == QEventPoint::Released ? 0.0 : 1.0;
        point.area = QRectF(0, 0, 1, 1);
        point.area.moveCenter(window->mapToGlobal(finger.at));
        points.append(point);
    }
    QWindowSystemInterface::handleTouchEvent<QWindowSystemInterface::SynchronousDelivery>(
            window, time, timedTouchDevice(), points);
}

inline void touchAt(QWindow *window, ulong time, QEventPoint::State state, QPointF at)
{
    touchAt(window, time, { { state, at } });
}

inline void panAt(QWindow *window, quint64 time, Qt::ScrollPhase phase, QPoint way, QPointF at)
{
    static const QPointingDevice device(QStringLiteral("touchpad"), 42,
                                        QInputDevice::DeviceType::TouchPad,
                                        QPointingDevice::PointerType::Finger,
                                        QInputDevice::Capability::Position
                                                | QInputDevice::Capability::PixelScroll,
                                        2, 1);
    QWheelEvent event(at, window->mapToGlobal(at), way, 2 * way, Qt::NoButton, Qt::NoModifier,
                      phase, false, Qt::MouseEventSynthesizedBySystem, &device);
    event.setTimestamp(time);
    QCoreApplication::sendEvent(window, &event);
}
