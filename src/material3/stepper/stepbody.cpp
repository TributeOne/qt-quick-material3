// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and from the Flutter framework, see stepbody.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "stepbody.h"

#include "motion/itemseen.h"
#include "steplook.h"
#include "stepperframe.h"

#include <QtGui/QHoverEvent>
#include <QtGui/QMouseEvent>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlContext>
#include <QtQml/QQmlInfo>
#include <QtQml/qqml.h>

namespace Material3 {

namespace {

// Takes every press and the hover of what is below it. A Flickable around it scrolls all the
// same: it filters the presses of what is in it.
class StepShield : public QQuickItem
{
public:
    explicit StepShield(QQuickItem *parent) : QQuickItem(parent)
    {
        setAcceptedMouseButtons(Qt::AllButtons);
        setAcceptHoverEvents(true);
        setZ(1);
    }

protected:
    void mousePressEvent(QMouseEvent *event) override { event->accept(); }
    void hoverEnterEvent(QHoverEvent *event) override { event->accept(); }
    void hoverMoveEvent(QHoverEvent *event) override { event->accept(); }
};

} // namespace

StepBody::StepBody(QQuickItem *parent) : QQuickItem(parent) { }

void StepBody::setOpen(bool open)
{
    if (m_open == open)
        return;
    m_open = open;
    if (!open)
        keepFocus();
    if (moves()) {
        m_fade.run(open);
        if (m_panel && m_fade.running)
            m_panel->setVisible(true);
        polish();
        MotionClock::run(this);
    } else {
        settle();
    }
    shield();
    emit openChanged();
}

void StepBody::setPanel(QQuickItem *panel)
{
    if (m_panel == panel)
        return;
    if (m_panel) {
        keepFocus();
        disconnect(m_panel, nullptr, this, nullptr);
        m_panel->setVisible(false);
    }
    m_panel = panel;
    if (m_panel) {
        connect(m_panel, &QQuickItem::heightChanged, this, &StepBody::contentChanged);
        m_panel->setWidth(width());
        m_panel->setVisible(m_open);
    }
    contentChanged();
    emit panelChanged();
}

void StepBody::componentComplete()
{
    QQuickItem::componentComplete();
    settle();
    polish();
}

void StepBody::itemChange(ItemChange change, const ItemChangeData &value)
{
    // nobody sees the rest of the way; also without a parent
    if (change == ItemVisibleHasChanged && !value.boolValue && isRunning())
        settle();
    QQuickItem::itemChange(change, value);
}

void StepBody::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (m_panel && newGeometry.width() != oldGeometry.width())
        m_panel->setWidth(newGeometry.width());
    if (m_shield)
        m_shield->setSize(size());
}

void StepBody::updatePolish()
{
    QQuickItem::updatePolish();
    m_new = false;
    place(m_height.layOut(m_open ? panelHeight() : 0.0));
    if (isRunning())
        MotionClock::run(this);
}

void StepBody::advance(double milliseconds)
{
    m_fade.advance(milliseconds);
    m_height.advance(milliseconds);
    if (m_panel && !m_open && m_fade.status == AnimationController::Dismissed)
        m_panel->setVisible(false);
    place(m_height.shown());
    polish();
}

// Whether a change has a way to show: whether the Stepper is in sight, not this box or its step.
// One that closes above the view moves everything that is seen below it.
bool StepBody::moves() const
{
    if (!isComponentComplete() || m_new)
        return false;
    for (const QQuickItem *item = parentItem(); item; item = item->parentItem()) {
        if (qobject_cast<const StepperFrame *>(item))
            return isInSight(item);
    }
    return false;
}

double StepBody::panelHeight() const
{
    return m_panel ? m_panel->height() : 0.0;
}

void StepBody::contentChanged()
{
    if (!isComponentComplete())
        return;
    if (moves())
        polish();
    else
        settle();
}

void StepBody::settle()
{
    m_fade.setValue(m_open ? 1.0 : 0.0);
    if (!isComponentComplete())
        return;
    if (m_panel)
        m_panel->setVisible(m_open);
    m_height.settle(m_open ? panelHeight() : 0.0);
    place(m_height.shown());
}

void StepBody::place(double height)
{
    setImplicitHeight(height);
    // always clipped, as a ClipRect is (flutter: widgets/animated_cross_fade.dart:406), or while
    // there is more than fits (flutter: rendering/animated_size.dart:274-276)
    setClip(!m_resting || height < panelHeight());
    if (!m_panel)
        return;
    // Alignment.center (S:988; flutter: widgets/animated_size.dart:32), or topCenter
    // (flutter: widgets/animated_cross_fade.dart:132)
    m_panel->setY(m_resting ? (height - panelHeight()) / 2 : 0.0);
    m_panel->setOpacity(StepLook::secondOpacity(m_fade.value));
}

void StepBody::keepFocus()
{
    if (!m_panel)
        return;
    const QQuickItem *scope = parentItem();
    while (scope && !scope->isFocusScope() && scope->parentItem())
        scope = scope->parentItem();
    QQuickItem *focused = scope ? scope->scopedFocusItem() : nullptr;
    if (!focused || !m_panel->isAncestorOf(focused))
        return;
    const auto *slot = qobject_cast<const StepSlot *>(m_panel);
    QQuickItem *header = slot ? slot->header() : m_header.data();
    if (header && header->isEnabled())
        header->setFocus(true, Qt::OtherFocusReason);
    else
        focused->setFocus(false, Qt::OtherFocusReason);
}

// A panel on its way out is under no pointer
void StepBody::shield()
{
    if (!m_shield && !m_open && isRunning())
        m_shield = new StepShield(this);
    if (!m_shield)
        return;
    m_shield->setSize(size());
    m_shield->setVisible(!m_open);
}

StepSlot::StepSlot(QQuickItem *parent) : QQuickItem(parent) { }

StepSlot::~StepSlot()
{
    // the content is the app's
    if (m_content && !m_made && m_content->parentItem() == this)
        m_content->setParentItem(nullptr);
}

void StepSlot::setContent(QQuickItem *content)
{
    if (m_content == content)
        return;
    if (m_content) {
        disconnect(m_content, nullptr, this, nullptr);
        if (m_made) {
            m_content->setVisible(false);
            m_content->deleteLater();
        } else if (m_content->parentItem() == this) {
            m_content->setParentItem(nullptr);
        }
    }
    m_made = false;
    m_content = content;
    if (m_content) {
        if (width() > 0.0)
            m_content->setWidth(width());
        m_content->setParentItem(this);
        connect(m_content, &QQuickItem::heightChanged, this, &StepSlot::layOut);
        connect(m_content, &QQuickItem::implicitWidthChanged, this, &StepSlot::layOut);
    }
    layOut();
    emit contentChanged();
}

void StepSlot::setComponent(QQmlComponent *component)
{
    if (m_component == component)
        return;
    m_component = component;
    if (isComponentComplete())
        make();
    emit componentChanged();
}

void StepSlot::setStepIndex(int index)
{
    if (m_stepIndex == index)
        return;
    m_stepIndex = index;
    if (m_made && m_content && m_content->metaObject()->indexOfProperty("stepIndex") >= 0)
        m_content->setProperty("stepIndex", index);
    emit stepIndexChanged();
}

void StepSlot::componentComplete()
{
    QQuickItem::componentComplete();
    if (m_component)
        make();
}

void StepSlot::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    // without a width yet every text would be a column of letters first
    if (m_content && newGeometry.width() != oldGeometry.width() && newGeometry.width() > 0.0)
        m_content->setWidth(newGeometry.width());
}

void StepSlot::make()
{
    if (!m_component) {
        setContent(nullptr);
        return;
    }
    QQmlContext *context = m_component->creationContext();
    QObject *object = m_component->beginCreate(context ? context : qmlContext(this));
    auto *made = qobject_cast<QQuickItem *>(object);
    if (!made) {
        if (object) {
            m_component->completeCreate();
            delete object;
            qmlWarning(this) << "the controls of a Stepper have to be an Item";
        } else {
            qmlWarning(this, m_component->errors());
        }
        return;
    }
    if (made->metaObject()->indexOfProperty("stepIndex") >= 0)
        m_component->setInitialProperties(made, { { QStringLiteral("stepIndex"), m_stepIndex } });
    made->setParent(this);
    const QPointer<QQmlComponent> component(m_component);
    setContent(made);
    m_made = true;
    component->completeCreate();
    layOut();
}

void StepSlot::layOut()
{
    setImplicitHeight(m_content ? m_content->height() : 0.0);
    setImplicitWidth(m_content ? m_content->implicitWidth() : 0.0);
}

} // namespace Material3
