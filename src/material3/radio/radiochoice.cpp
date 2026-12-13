// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework, see radiochoice.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "radiochoice.h"

#include <QtQuick/QQuickWindow>
#include <QtGui/QKeyEvent>
#include <QtCore/QHash>

#include <algorithm>
#include <utility>

namespace Material3 {

RadioChoice::RadioChoice(QObject *parent) : QObject(parent) { }

RadioChoice::~RadioChoice()
{
    if (m_stops)
        m_stops->remove(this);
}

void RadioChoice::setButton(QQuickItem *button)
{
    if (m_button == button)
        return;
    if (m_button)
        disconnect(m_button, nullptr, this, nullptr);
    m_button = button;
    if (button)
        connect(button, &QQuickItem::windowChanged, this, &RadioChoice::enrol);
    enrol();
    emit buttonChanged();
}

void RadioChoice::setGroup(QObject *group)
{
    if (m_group == group)
        return;
    m_group = group;
    emit groupChanged();
}

void RadioChoice::enrol()
{
    QQuickWindow *window = m_button ? m_button->window() : nullptr;
    RadioStops *stops = window ? RadioStops::of(window) : nullptr;
    if (m_stops == stops)
        return;
    if (m_stops)
        m_stops->remove(this);
    m_stops = stops;
    if (stops)
        stops->add(this);
}

const QObject *RadioChoice::choosesWith() const
{
    if (m_group)
        return m_group;
    return m_button && m_button->property("autoExclusive").toBool() ? m_button->parentItem()
                                                                    : nullptr;
}

bool RadioChoice::canBeChosen() const
{
    return m_button && m_button->isEnabled() && m_button->isVisible();
}

bool RadioChoice::isChosen() const
{
    return m_button && m_button->property("checked").toBool();
}

QList<int> RadioChoice::readingOrder(const QList<QRectF> &places, bool mirrored)
{
    QList<int> left(places.size());
    for (int i = 0; i < left.size(); ++i)
        left[i] = i;
    std::stable_sort(left.begin(), left.end(),
                     [&](int a, int b) { return places.at(a).top() < places.at(b).top(); });
    QList<int> order;
    while (!left.isEmpty()) {
        const QRectF top = places.at(left.constFirst());
        int next = left.constFirst();
        for (const int other : std::as_const(left)) {
            const QRectF place = places.at(other);
            if (place.top() >= top.bottom() || place.bottom() <= top.top())
                continue;
            if (mirrored ? place.right() > places.at(next).right()
                         : place.left() < places.at(next).left())
                next = other;
        }
        order.append(next);
        left.removeOne(next);
    }
    return order;
}

QList<RadioChoice *> RadioChoice::inReadingOrder(const QList<RadioChoice *> &choices)
{
    QList<QRectF> places;
    for (const RadioChoice *choice : choices) {
        const QQuickItem *button = choice->m_button;
        places.append(button->mapRectToScene(QRectF(QPointF(), button->size())));
    }
    const bool mirrored = !choices.isEmpty()
            && choices.constFirst()->m_button->property("mirrored").toBool();
    QList<RadioChoice *> sorted;
    for (const int index : readingOrder(places, mirrored))
        sorted.append(choices.at(index));
    return sorted;
}

bool RadioChoice::takesKey(int key, int modifiers)
{
    switch (key) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        // ActivateIntent (flutter: widgets/app.dart:1265-1267); Space comes from the template
        return m_button && QMetaObject::invokeMethod(m_button, "click");
    case Qt::Key_Left:
    case Qt::Key_Up:
    case Qt::Key_Right:
    case Qt::Key_Down:
        // SingleActivator (RG:90-96) wants no modifier; an arrow key has that of the keypad on
        // macOS. Left is back in a mirrored layout too, as there.
        return (modifiers & ~int(Qt::KeypadModifier)) == 0
                && step(key == Qt::Key_Right || key == Qt::Key_Down);
    default:
        return false;
    }
}

// _selectRadioInDirection (RG:170-206)
bool RadioChoice::step(bool forward)
{
    const QObject *with = choosesWith();
    if (!with || !m_stops)
        return false;
    QList<RadioChoice *> others;
    int size = 0;
    for (RadioChoice *choice : m_stops->choices()) {
        if (choice->choosesWith() != with)
            continue;
        ++size;
        if (choice->canBeChosen())
            others.append(choice);
    }
    if (size < 2 || others.isEmpty())
        return false;
    others = inReadingOrder(others);
    const qsizetype count = others.size();
    const qsizetype here = others.indexOf(this);
    const qsizetype next = here < 0 ? 0 : (here + (forward ? 1 : count - 1)) % count;
    const QPointer<QQuickItem> button = others.at(next)->m_button;
    // toggled() and clicked(), as for a tap; the app may take the button away in them
    QMetaObject::invokeMethod(button, "click");
    if (button)
        button->forceActiveFocus(forward ? Qt::TabFocusReason : Qt::BacktabFocusReason);
    return true;
}

RadioStops::RadioStops(QQuickWindow *window) : QObject(window)
{
    // Told when the key has chosen the next item, before the items tell their activeFocus (Qt
    // 6.11.3: qquickdeliveryagent.cpp:532-535): what an app binds to that comes after giveBack()
    connect(window, &QWindow::focusObjectChanged, this, &RadioStops::giveBack);
}

RadioStops *RadioStops::of(QQuickWindow *window)
{
    if (auto *stops = window->findChild<RadioStops *>(Qt::FindDirectChildrenOnly))
        return stops;
    return new RadioStops(window);
}

void RadioStops::add(RadioChoice *choice)
{
    if (!m_watching)
        parent()->installEventFilter(this);
    m_watching = true;
    m_choices.append(choice);
}

void RadioStops::remove(RadioChoice *choice)
{
    m_choices.removeOne(choice);
    if (!m_choices.isEmpty())
        return;
    parent()->removeEventFilter(this);
    m_watching = false;
}

bool RadioStops::eventFilter(QObject *, QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        if (key == Qt::Key_Tab || key == Qt::Key_Backtab)
            leaveOut();
    }
    return false;
}

// _SkipUnselectedRadioPolicy.sortDescendants (RG:350-385)
void RadioStops::leaveOut()
{
    giveBack();
    QHash<const QObject *, QList<RadioChoice *>> groups;
    for (RadioChoice *choice : std::as_const(m_choices)) {
        const QObject *with = choice->choosesWith();
        // what its app has left out is no stop in any case
        if (with && choice->canBeChosen() && choice->m_button->activeFocusOnTab())
            groups[with].append(choice);
    }
    for (const QList<RadioChoice *> &group : std::as_const(groups)) {
        if (group.size() < 2)
            continue;
        const auto chosen = std::find_if(group.cbegin(), group.cend(),
                                         [](const RadioChoice *choice) {
                                             return choice->isChosen();
                                         });
        const RadioChoice *stop = chosen != group.cend()
                ? *chosen
                : RadioChoice::inReadingOrder(group).constFirst();
        for (const RadioChoice *choice : group) {
            // the one with the focus stays in its place in the chain (RG:375-380)
            if (choice != stop && !choice->m_button->hasActiveFocus())
                m_leftOut.append(choice->m_button);
        }
    }
    if (m_leftOut.isEmpty())
        return;
    // an app may hear of it, and change what it likes
    const QList<QPointer<QQuickItem>> buttons = m_leftOut;
    for (const QPointer<QQuickItem> &button : buttons) {
        if (button)
            button->setActiveFocusOnTab(false);
    }
    // At the latest before the next event: a key that moved no focus has been worked off too
    QMetaObject::invokeMethod(this, &RadioStops::giveBack, Qt::QueuedConnection);
}

void RadioStops::giveBack()
{
    const QList<QPointer<QQuickItem>> buttons = std::exchange(m_leftOut, {});
    for (const QPointer<QQuickItem> &button : buttons) {
        if (button)
            button->setActiveFocusOnTab(true);
    }
}

} // namespace Material3
