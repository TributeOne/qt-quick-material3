// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter), see
// caretreveal.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QVariantAnimation>

QT_BEGIN_NAMESPACE
class QQuickItem;
QT_END_NAMESPACE

namespace Material3 {

// One Flickable that is scrolled for an item in it, at once or in 100 ms. The inside of
// CaretReveal. Flickable is used by its properties and signals, since its class is private
// in Qt.
//
// It is connected to the Flickable only while it scrolls it.
class FlickableScroll : public QObject
{
    Q_OBJECT

public:
    explicit FlickableScroll(QQuickItem *flickable);

    // Whether the item is a Flickable, or of a type made of one, and has the other item in
    // what it scrolls
    static bool scrolls(const QQuickItem *flickable, const QQuickItem *item);

    QQuickItem *flickable() const { return m_flickable; }
    // Returns whether it does: the user's finger may have it
    bool scrollTo(qreal contentY, bool animated);
    // Has a scroller of the app's hear that contentY is written by somebody else now. After
    // an animated scrollTo(), once no place is told from this Flickable any more
    void takeOver();

    // The height and the bottom margin last seen (CaretReveal)
    qreal height = 0;
    qreal bottomMargin = 0;

public slots:
    void stop();

private slots:
    void contentYMoved();

private:
    void write(qreal contentY);
    void step(qreal progress);
    bool springsBack(qreal contentY) const;

    QPointer<QQuickItem> m_flickable;
    QVariantAnimation m_animation;
    qreal m_from = 0;
    qreal m_to = 0;
    // What contentY was after the last write, and whether one is going on
    qreal m_written = 0;
    bool m_writing = false;
};

} // namespace Material3
