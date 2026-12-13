// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQml/qqml.h>
#include <QtCore/QObject>

QT_BEGIN_NAMESPACE
class QQuickItem;
QT_END_NAMESPACE

namespace Material3 {

// The attached mark of a popup that moves out of the keyboard's way by itself, with what is
// in it. It is the inside of Dialog and not an interface for apps.
//
// A Dialog follows the keyboard in 100 ms of its own, so on the way the keyboard lies over
// what will stand above it. What brings a part of a Flickable into view (Reveal) would
// scroll the content away for that, further than needed, and it would stay there. In the
// source a scrolled view does not know of the keyboard at all. So inside such a popup the
// keyboard covers nothing. A BottomSheet stays where it is and has no mark: there the
// keyboard covers what it lies over.
class KeyboardRoom : public QObject
{
    Q_OBJECT
    // Whether the popup makes the room now
    Q_PROPERTY(bool made READ isMade WRITE setMade NOTIFY madeChanged FINAL)
    QML_ELEMENT
    QML_UNCREATABLE("KeyboardRoom is an attached property.")
    QML_ATTACHED(KeyboardRoom)

public:
    explicit KeyboardRoom(QObject *parent = nullptr);

    static KeyboardRoom *qmlAttachedProperties(QObject *object);

    bool isMade() const { return m_made; }
    void setMade(bool made);

    // Whether the item is in a popup that makes the room
    static bool madeFor(const QQuickItem *item);

signals:
    void madeChanged();

private:
    bool m_made = false;
};

} // namespace Material3
