// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library, see expansionpanelslayout.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "expansionpanelslayout.h"

#include "expansionpanelframe.h"
#include "motion/itemseen.h"

#include <QtQml/QQmlContext>
#include <QtQml/QQmlInfo>
#include <QtQml/qqml.h>
#include <QtCore/QScopedValueRollback>

#include <algorithm>
#include <array>
#include <utility>

namespace Material3 {

ExpansionPanelsLayout::ExpansionPanelsLayout(QQuickItem *parent) : ChildLayout(parent) { }

// Whether what has just changed has a way to show
void ExpansionPanelsLayout::decide()
{
    if (!isComponentComplete() || m_placing || m_new)
        return;
    // the row of a view that is another one in this step is told of it later (beginAnew())
    if (isInSight(this))
        listenToReuse(this, SLOT(beginAnew()));
    else
        m_atOnce = true;
}

void ExpansionPanelsLayout::panelChanged()
{
    decide();
    changed();
}

void ExpansionPanelsLayout::forceLayout()
{
    decide();
    ChildLayout::forceLayout();
}

void ExpansionPanelsLayout::setAnimationDuration(int milliseconds)
{
    if (m_animationDuration == milliseconds)
        return;
    m_animationDuration = milliseconds;
    emit animationDurationChanged();
}

void ExpansionPanelsLayout::setHeaderPadding(const QMarginsF &padding)
{
    if (m_headerPadding == padding)
        return;
    m_headerPadding = padding;
    panelChanged();
    emit expandedHeaderPaddingChanged();
}

void ExpansionPanelsLayout::setExpandedHeaderTopPadding(qreal padding)
{
    QMarginsF all = m_headerPadding;
    all.setTop(padding);
    setHeaderPadding(all);
}

void ExpansionPanelsLayout::setExpandedHeaderLeftPadding(qreal padding)
{
    QMarginsF all = m_headerPadding;
    all.setLeft(padding);
    setHeaderPadding(all);
}

void ExpansionPanelsLayout::setExpandedHeaderRightPadding(qreal padding)
{
    QMarginsF all = m_headerPadding;
    all.setRight(padding);
    setHeaderPadding(all);
}

void ExpansionPanelsLayout::setExpandedHeaderBottomPadding(qreal padding)
{
    QMarginsF all = m_headerPadding;
    all.setBottom(padding);
    setHeaderPadding(all);
}

void ExpansionPanelsLayout::setDividerColor(const QColor &color)
{
    if (m_dividerColor == color)
        return;
    m_dividerColor = color;
    panelChanged();
    emit dividerColorChanged();
}

void ExpansionPanelsLayout::setElevation(qreal elevation)
{
    if (m_elevation == elevation)
        return;
    m_elevation = elevation;
    if (isComponentComplete())
        checkElevation();
    emit elevationChanged();
}

void ExpansionPanelsLayout::setExpandIconColor(const QColor &color)
{
    if (m_expandIconColor == color)
        return;
    m_expandIconColor = color;
    emit expandIconColorChanged();
}

void ExpansionPanelsLayout::setMaterialGapSize(qreal size)
{
    if (m_gapSize == size)
        return;
    m_gapSize = size;
    panelChanged();
    emit materialGapSizeChanged();
}

void ExpansionPanelsLayout::setExpandable(bool expandable)
{
    if (m_expandable == expandable)
        return;
    m_expandable = expandable;
    emit expandableChanged();
}

// didUpdateWidget (EP:320-336)
void ExpansionPanelsLayout::setRadio(bool radio)
{
    if (m_radio == radio)
        return;
    m_radio = radio;
    if (isComponentComplete()) {
        if (radio)
            openInitialPanel();
        else
            m_isOneOpen = false;
    }
    emit radioChanged();
}

void ExpansionPanelsLayout::setInitialOpenPanelValue(const QVariant &value)
{
    if (m_initialValue == value)
        return;
    m_initialValue = value;
    emit initialOpenPanelValueChanged();
}

void ExpansionPanelsLayout::setShadow(QQmlComponent *shadow)
{
    if (m_shadow == shadow)
        return;
    m_shadow = shadow;
    emit shadowChanged();
}

QList<ExpansionPanelFrame *> ExpansionPanelsLayout::panels() const
{
    QList<ExpansionPanelFrame *> found;
    const auto children = childItems();
    for (QQuickItem *child : children) {
        if (auto *panel = qobject_cast<ExpansionPanelFrame *>(child))
            found.append(panel);
    }
    return found;
}

// EP:310-315, 377-384
void ExpansionPanelsLayout::openInitialPanel()
{
    m_checksValues = true;
    polish();
    const auto all = panels();
    m_isOneOpen = m_initialValue.isValid()
            && std::any_of(all.cbegin(), all.cend(), [this](const ExpansionPanelFrame *panel) {
                   return panel->value() == m_initialValue;
               });
    m_openValue = m_isOneOpen ? m_initialValue : QVariant();
    applyState();
}

// _isChildExpanded with radio (EP:346-350)
void ExpansionPanelsLayout::applyState()
{
    if (!hasTheState())
        return;
    const auto all = panels();
    QList<QPointer<ExpansionPanelFrame>> held(all.cbegin(), all.cend());
    for (const QPointer<ExpansionPanelFrame> &panel : std::as_const(held)) {
        if (panel)
            panel->applyExpanded(m_isOneOpen && panel->value() == m_openValue);
    }
}

void ExpansionPanelsLayout::valuesChanged()
{
    // looked at before the next frame: a row that comes at the front gives the values of all others
    // one after the other
    if (hasTheState()) {
        m_checksValues = true;
        panelChanged();
    }
}

// The assertion of EP:309, 324
void ExpansionPanelsLayout::checkValues() const
{
    const auto all = panels();
    for (qsizetype i = 1; i < all.size(); ++i) {
        for (qsizetype j = 0; j < i; ++j) {
            if (all.at(i)->value() == all.at(j)->value()) {
                qmlWarning(this) << "the value of every ExpansionPanel in a list with radio has "
                                    "to be another one";
                return;
            }
        }
    }
}

// The assertion of EP:388-392: the elevations of kElevationToShadow (shadows.dart:46)
void ExpansionPanelsLayout::checkElevation() const
{
    static constexpr std::array<double, 11> known { 0, 1, 2, 3, 4, 6, 8, 9, 12, 16, 24 };
    if (std::find(known.cbegin(), known.cend(), m_elevation) == known.cend()) {
        qmlWarning(this) << "the elevation of an ExpansionPanelList is one of 0, 1, 2, 3, 4, 6, "
                            "8, 9, 12, 16 and 24";
    }
}

void ExpansionPanelsLayout::press(ExpansionPanelFrame *panel)
{
    // a handler may remove the panel, or the list
    const QPointer<ExpansionPanelsLayout> list(this);
    const QPointer<ExpansionPanelFrame> pressed(panel);
    const auto all = panels();
    const int index = int(all.indexOf(panel));
    if (index < 0)
        return;
    const bool wasExpanded = panel->isExpanded();
    if (m_radio) {
        // the one that closes is told first, while it is still open (EP:358-371)
        QList<int> closing;
        for (int i = 0; i < all.size(); ++i) {
            if (i != index && m_isOneOpen && all.at(i)->value() == m_openValue)
                closing.append(i);
        }
        for (const int other : std::as_const(closing)) {
            emit toggled(other, false);
            if (!list || !pressed)
                return;
        }
        m_isOneOpen = !wasExpanded;
        m_openValue = wasExpanded ? QVariant() : panel->value();
        applyState();
    } else if (m_expandable) {
        panel->setExpanded(!wasExpanded);
    }
    if (list)
        emit toggled(index, !wasExpanded);
}

void ExpansionPanelsLayout::componentComplete()
{
    ChildLayout::componentComplete();
    checkElevation();
    if (m_radio)
        openInitialPanel();
    beginAnew();
}

void ExpansionPanelsLayout::itemChange(ItemChange change, const ItemChangeData &value)
{
    if (change == ItemChildAddedChange || change == ItemChildRemovedChange) {
        decide();
        m_checksValues = true;
        // before ChildLayout, which arranges with it
        if (change == ItemChildAddedChange)
            connect(value.item, &QQuickItem::visibleChanged, this, &ExpansionPanelsLayout::decide);
    }
    // also what changes together with it is there for the first time
    if (change == ItemVisibleHasChanged && value.boolValue) {
        m_new = true;
        polish();
    }
    ChildLayout::itemChange(change, value);
    // nobody sees the rest of the way
    if (change == ItemVisibleHasChanged && !value.boolValue && isRunning()) {
        m_atOnce = true;
        ChildLayout::forceLayout();
    }
}

void ExpansionPanelsLayout::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    if (newGeometry.width() != oldGeometry.width())
        decide();
    ChildLayout::geometryChange(newGeometry, oldGeometry);
    if (m_new)
        polish();
}

// What is shown now is there for the first time, up to the next frame: also the changes that
// follow in this step belong to it
void ExpansionPanelsLayout::beginAnew()
{
    if (!isComponentComplete())
        return;
    m_new = true;
    polish();
    ChildLayout::forceLayout();
}

void ExpansionPanelsLayout::updatePolish()
{
    ChildLayout::updatePolish();
    // without a width no body has its height yet
    if (width() > 0.0)
        m_new = false;
    if (std::exchange(m_checksValues, false) && m_radio)
        checkValues();
}

void ExpansionPanelsLayout::advance(double milliseconds)
{
    for (ExpansionPanelMotion &motion : m_motions)
        motion.advance(milliseconds);
    m_material.advance(milliseconds);
    ChildLayout::forceLayout();
}

bool ExpansionPanelsLayout::isRunning() const
{
    return m_material.isRunning()
            || std::any_of(m_motions.cbegin(), m_motions.cend(),
                           [](const ExpansionPanelMotion &motion) { return motion.isRunning(); });
}

// build() (EP:387-502, MM:532-608)
void ExpansionPanelsLayout::arrange(const QList<QQuickItem *> &children)
{
    // the sizes of the panels are set here, and read after they are
    setArrangesOnce(true);
    const QScopedValueRollback<bool> placing(m_placing, true);
    applyState(); // a panel that has just come

    QList<ExpansionPanelFrame *> shown;
    for (QQuickItem *child : children) {
        if (auto *panel = qobject_cast<ExpansionPanelFrame *>(child))
            shown.append(panel);
    }
    const qsizetype count = shown.size();
    const qsizetype before = m_motions.size();
    const bool atOnce = std::exchange(m_atOnce, false) || m_new;

    m_motions.resize(count);
    QList<bool> gaps(std::max<qsizetype>(0, count - 1));
    for (qsizetype i = 0; i < count; ++i) {
        ExpansionPanelFrame *panel = shown.at(i);
        ExpansionPanelMotion &motion = m_motions[i];
        const bool expanded = panel->isExpanded();
        const QMarginsF margin = expanded ? m_headerPadding : QMarginsF();
        const bool still = atOnce || i >= before;
        if (still)
            motion.show(expanded, margin);
        else
            motion.update(expanded, margin, m_animationDuration);
        panel->giveWidth(width(), motion);
        const double height = expanded ? panel->wholeBodyHeight() : 0.0;
        if (still)
            motion.showBody(height);
        else
            motion.layOutBody(height, m_animationDuration);
        // a gap on both sides of an open panel, and one between two of them (EP:397-404, 486-493)
        if (i < count - 1)
            gaps[i] = expanded || shown.at(i + 1)->isExpanded();
    }
    m_material.update(gaps, count, m_dividerColor, atOnce);

    double y = 0.0;
    double implicitWidth = 0.0;
    QList<QRectF> pieces;
    for (qsizetype i = 0; i < count; ++i) {
        ExpansionPanelFrame *panel = shown.at(i);
        const bool parted = m_material.hasGap(i - 1);
        if (parted)
            y += m_gapSize * m_material.gapShare(i - 1);
        if (i == 0 || parted)
            pieces.append(QRectF(0.0, y, width(), 0.0));
        panel->setPosition({ 0.0, y });
        panel->setWidth(width());
        const double height = panel->place(m_motions.at(i), m_material, i);
        panel->setHeight(height);
        y += height;
        pieces.last().setBottom(y);
        implicitWidth = std::max(implicitWidth, panel->implicitWidth());
    }
    placeShadows(pieces);
    setImplicitSize(implicitWidth, y);

    if (isRunning())
        MotionClock::run(this);
}

// Below all slices, one for every piece between two gaps, with the corners of the material on all
// of them also while a gap opens (MM:677-703)
void ExpansionPanelsLayout::placeShadows(const QList<QRectF> &pieces)
{
    while (m_shadow && m_shadows.size() < pieces.size()) {
        QQmlContext *context = m_shadow->creationContext();
        if (!context)
            context = qmlContext(this);
        // a list that is deleted later has none any more, while its clock may still tick
        if (!context || !context->isValid())
            return;
        auto *shadow = qobject_cast<QQuickItem *>(m_shadow->create(context));
        if (!shadow)
            return;
        shadow->setParent(this);
        shadow->setParentItem(this);
        m_shadows.append(shadow);
    }
    for (qsizetype i = 0; i < m_shadows.size(); ++i) {
        QQuickItem *shadow = m_shadows.at(i);
        if (!shadow)
            continue;
        shadow->setVisible(i < pieces.size());
        if (i < pieces.size()) {
            shadow->setPosition(pieces.at(i).topLeft());
            shadow->setSize(pieces.at(i).size());
        }
    }
}

} // namespace Material3
