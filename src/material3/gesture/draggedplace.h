// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/Qt>
#include <QtQuick/QQuickItem>

#include <optional>

namespace Material3 {

class ReleaseVelocity;

// The place of a Flickable's content, for a part whose content can move under a finger that rests
// on it: another tab or month, an animation, a wheel. The inside of the parts, not for apps.
//
// The source drags on from where the content is then (flutter 3.47.9:
// widgets/scrollable.dart:869-880, scroll_position_with_single_context.dart:114-126). A Flickable
// begins at the place its content had at the press (Qt 6.11.3: qquickflickable.cpp:1331, 1385),
// and only after that first step it says that it drags (:3259-3266). From that signal on the finger
// drags on from what is written to the content (:333-336, :840-844), so this writes it back there.
//
// It is for a plain Flickable: a ListView and its like have ends of their own.
//
// The part listens to moved() and not to the Flickable's contentXChanged() or contentYChanged().
// It takes no event and no grab, and of the Flickable it writes the place only: a margin that is
// bound stays so, and a content without a size of its own (contentWidth below 0) is as wide as the
// Flickable here too.
//
// Where the first step goes back to the place at the press, as without this:
// - the content lies outside the ends it had at the press, between which a Flickable holds every
//   step of the drag (:1185-1188, :1332-1339): on a new page beyond the old end, or on the last
//   page of a wider view;
// - the content has become shorter and lies at its new end. Written back there, a finger that pulls
//   on goes past that end, up to the old one, and the content comes back only with the lift;
// - the first step goes elsewhere and is not known as one: the finger caught a flick of the
//   Flickable itself, or its content beyond the ends, or Flickable.synchronousDrag is on;
// - it is the second drag of one press: another finger goes on after the first is lifted, or
//   Flickable.interactive was switched off and on again.
// An app that listens to the Flickable itself hears both steps, in one call and with no frame
// between them. And who writes the very place of the press in the same event that begins the drag,
// after the content was elsewhere, is taken for the first step: that write is lost.
class DraggedPlace : public QObject
{
    Q_OBJECT

public:
    explicit DraggedPlace(QObject *parent = nullptr);

    // fingers is the part's own, for a scroll view (ReleaseVelocity::ScrollView) and set to the
    // same Flickable. To be called before the part connects to the Flickable itself: the signals
    // of its drag then reach the part with the content back in its place. Another Flickable, or
    // nullptr, lets go of the one before and forgets its press.
    void follow(QQuickItem *flickable, Qt::Orientation orientation, ReleaseVelocity *fingers);

    // Where the content was as the last drag began, in the Flickable's pixels: the way of the
    // finger (ReleaseVelocity::liftedWay()) counts from here. Until the Flickable says again that
    // it drags, which it does with every event of a touchpad's momentum too.
    double dragBegan() const { return m_dragBegan; }

protected:
    bool eventFilter(QObject *window, QEvent *event) override;

signals:
    // The content is at another place, whoever moved it. It comes at once, inside the Flickable's
    // own signal, but not for the first step of a drag that is undone here. Later, but before the
    // next frame and before the next event of a finger, only where the content comes back to the
    // very place of the press with the finger down and no drag begun: that is what the first step
    // looks like. In a slot of this destroy(), deleteLater() or a Loader may let the part go, and
    // this with it.
    void moved();

private slots:
    void press();
    void lift();
    void read();
    void begin();

private:
    double value(const char *name) const;
    double place() const;
    double end() const;
    bool canGoBack() const;
    void giveUp();

    QPointer<QQuickItem> m_flickable;
    QPointer<ReleaseVelocity> m_fingers;
    Qt::Orientation m_orientation = Qt::Horizontal;
    // The place at the press: none without a finger, and none once it drags
    std::optional<double> m_pressed;
    int m_presses = 0;
    // The end at the press, and the margin in it
    double m_pressedEnd = 0.0;
    double m_pressedMargin = 0.0;
    // As moved() has told it, and as it is seen
    double m_last = 0.0;
    double m_dragBegan = 0.0;
    // The content is back at the place of the press, perhaps with the first step
    bool m_steppedBack = false;
    bool m_writing = false;
};

} // namespace Material3
