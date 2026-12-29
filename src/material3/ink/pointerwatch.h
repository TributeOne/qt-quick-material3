// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>
#include <QtCore/QOperatingSystemVersion>

namespace Material3 {

// The singleton PointerWatch: whether the last pointer the windows of the application heard
// of was a finger, and whether a focus is to be shown. It is the inside of HoverSensor and of
// what shows a focus without the control's visualFocus, and not an interface for apps.
//
// Qt Quick keeps the last place of a finger as it keeps that of a mouse, and hovers in
// every frame that changes the scene what lies there, with a mouse as the device (Qt
// 6.11.3: QQuickDeliveryAgentPrivate::handleTouchEvent() and
// flushFrameSynchronousEvents()). An item cannot tell the two apart: a list that scrolls
// brings rows under a finger that never saw it go down. The events of the window can.
//
// One filter for the application. A mouse event that was made from a touch counts as
// nothing.
//
// showsFocus is the source's FocusHighlightMode (flutter: widgets/focus_manager.dart:2191-2238,
// 2342-2395): a finger and a stylus, one that hovers too, switch it off, a key switches it on,
// pressed or released, and a mouse changes nothing. Before the first of them the operating system
// decides, see showsFocusAtFirst().
//
// Every QML engine has a PointerWatch of its own, made when QML first reads it, and it knows
// nothing of what came before: what shows a focus reads it when it is made, not when it opens.
//
// Known deviations from the source, which leaves out the keys of Android's virtual device and those
// that the on-screen keyboard has marked (focus_manager.dart:2206-2220). Qt passes on neither the
// device nor the mark (Qt 6.11.3: QtInputDelegate.onKeyDown()). So the keys of the on-screen
// keyboard switch the focus on here, and the back key, which the system sends from the virtual
// device for its own button and its gesture, never does, that of a real keyboard included.
class PointerWatch : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool finger READ isFinger NOTIFY fingerChanged FINAL)
    Q_PROPERTY(bool showsFocus READ showsFocus NOTIFY showsFocusChanged FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit PointerWatch(QObject *parent = nullptr);
    // As on the given system, for tests
    explicit PointerWatch(QOperatingSystemVersion::OSType system, QObject *parent = nullptr);

    // True from the moment a finger goes down until a mouse moves or presses
    bool isFinger() const { return m_finger; }

    bool showsFocus() const { return m_showsFocus; }
    // Before any input: not on Android and iOS, where a mouse that is heard of before a finger, a
    // stylus or a key switches it on (focus_manager.dart:2373-2395, which asks for a mouse that has
    // sent events, rendering/mouse_tracker.dart:284-285)
    static bool showsFocusAtFirst(QOperatingSystemVersion::OSType system);

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void fingerChanged();
    void showsFocusChanged();

private:
    void setFinger(bool finger);
    void setShowsFocus(bool shows);

    bool m_finger = false;
    bool m_showsFocus;
    // A finger, a stylus or a key has been heard of
    bool m_focusDecided = false;
};

} // namespace Material3
