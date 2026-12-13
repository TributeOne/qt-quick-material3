// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The singleton PointerWatch: whether the last pointer the windows of the application heard
// of was a finger. It is the inside of HoverSensor and not an interface for apps.
//
// Qt Quick keeps the last place of a finger as it keeps that of a mouse, and hovers in
// every frame that changes the scene what lies there, with a mouse as the device (Qt
// 6.11.3: QQuickDeliveryAgentPrivate::handleTouchEvent() and
// flushFrameSynchronousEvents()). An item cannot tell the two apart: a list that scrolls
// brings rows under a finger that never saw it go down. The events of the window can.
//
// One filter for the application. A mouse event that was made from a touch counts as
// nothing.
class PointerWatch : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool finger READ isFinger NOTIFY fingerChanged FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit PointerWatch(QObject *parent = nullptr);

    // True from the moment a finger goes down until a mouse moves or presses
    bool isFinger() const { return m_finger; }

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void fingerChanged();

private:
    void setFinger(bool finger);

    bool m_finger = false;
};

} // namespace Material3
