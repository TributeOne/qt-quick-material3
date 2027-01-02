// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library, see chiplayout.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "chiplayout.h"

#include <QtCore/qnumeric.h>

#include <algorithm>

namespace Material3 {

// EdgeInsets.lerp of 8 and 4 to each side by clampDouble(ratio - 1, 0, 1)
// (generated/filter_chip_defaults_m3.g.dart:111-119)
qreal ChipLayout::labelPaddingFor(qreal fontSizeRatio)
{
    const qreal t = std::clamp(fontSizeRatio - 1.0, 0.0, 1.0);
    return 8.0 + (4.0 - 8.0) * t;
}

ChipLayout::Geometry ChipLayout::compute(const Input &input)
{
    Geometry geometry;
    const qreal horizontalPadding = input.leftPadding + input.rightPadding;
    const qreal verticalPadding = input.topPadding + input.bottomPadding;
    // the constraints of the render object, inside the Ink's padding (see the header)
    const qreal maximumWidth = qMax(0.0, input.maximumWidth - 2 * sideWidth);

    // chip.dart:1931-1934; the label's padding has no vertical part
    // (generated/filter_chip_defaults_m3.g.dart:115-116)
    const qreal contentSize = qMax(chipHeight - verticalPadding, input.labelHeight);
    geometry.contentSize = contentSize;

    // _layoutAvatar and _layoutDeleteIcon (chip.dart:1857-1883)
    const bool hasAvatarSlot = input.showCheckmark || input.hasAvatar;
    const bool deleteIconShowing = input.deleteDrawer > 0.0;
    // a chip without a label has no label's box, and while its delete icon does not show it
    // is a square (see the header)
    const qreal labelPadding = input.hasLabel ? input.labelPadding : 0.0;
    const bool square = !input.hasLabel && !deleteIconShowing;
    geometry.avatarWidth = hasAvatarSlot ? contentSize * input.avatarDrawer : 0.0;
    geometry.deleteWidth = deleteIconShowing ? contentSize * input.deleteDrawer : 0.0;

    // _labelConstraintsFrom (chip.dart:1836-1855)
    const qreal freeSpace = maximumWidth - geometry.avatarWidth - geometry.deleteWidth
            - 2 * labelPadding - horizontalPadding;
    const qreal maximumLabelWidth = qMax(0.0, freeSpace);
    if (input.hasLabel) {
        geometry.labelWidth = qIsFinite(maximumLabelWidth)
                ? qMin(input.labelWidth, maximumLabelWidth)
                : input.labelWidth;
    }

    // chip.dart:1946-1956: the label with its padding, half of the density's adjustment on the
    // height, and the padding around all of it
    const qreal labelBoxWidth = geometry.labelWidth + 2 * labelPadding;
    const qreal densityAdjustment = input.densityDy / 2.0;
    const qreal overallWidth = geometry.avatarWidth + labelBoxWidth + geometry.deleteWidth;
    const qreal overallHeight = contentSize + densityAdjustment;
    geometry.width = qMin(overallWidth + horizontalPadding, maximumWidth) + 2 * sideWidth;
    geometry.height = qMax(0.0, overallHeight + verticalPadding) + 2 * sideWidth;
    if (square)
        geometry.width = qMin(geometry.height - 2 * sideWidth, maximumWidth) + 2 * sideWidth;

    // centerLayout (chip.dart:1979-1988)
    const auto centered = [&](qreal boxHeight) {
        return (contentSize - boxHeight + densityAdjustment) / 2.0;
    };

    // the offsets inside the padding (chip.dart:1993-2059); a slot's box is always the whole
    // square
    qreal avatarX = 0.0;
    qreal avatarY = 0.0;
    qreal labelX = 0.0;
    qreal deleteX = 0.0;
    qreal deleteY = 0.0;
    if (input.mirrored) {
        qreal start = overallWidth;
        if (hasAvatarSlot) {
            avatarX = start - geometry.avatarWidth;
            avatarY = centered(contentSize);
            start -= geometry.avatarWidth;
        }
        labelX = start - labelBoxWidth;
        start -= labelBoxWidth;
        if (deleteIconShowing) {
            deleteX = start - geometry.deleteWidth;
            deleteY = centered(contentSize);
        }
    } else {
        qreal start = 0.0;
        if (hasAvatarSlot) {
            avatarX = start - contentSize + geometry.avatarWidth;
            avatarY = centered(contentSize);
            start += geometry.avatarWidth;
        }
        labelX = start;
        start += labelBoxWidth;
        start -= contentSize - geometry.deleteWidth;
        if (deleteIconShowing) {
            deleteX = start;
            deleteY = centered(contentSize);
        }
    }

    // chip.dart:2060-2066, and the Ink's padding
    const qreal left = sideWidth + input.leftPadding;
    const qreal top = sideWidth + input.topPadding;
    geometry.avatarX = left + avatarX;
    geometry.avatarY = top + avatarY;
    geometry.labelX = left + labelX + labelPadding;
    geometry.labelY = top + centered(input.labelHeight);
    geometry.deleteX = left + deleteX;
    geometry.deleteY = top + deleteY;
    // the slot's box in the middle of the square, in both directions
    if (square)
        geometry.avatarX = (geometry.width - contentSize) / 2.0;

    // chip.dart:2166-2171
    const qreal checkmarkInset = contentSize * (1.0 - checkmarkShare) / 2.0;
    geometry.checkmarkSize = contentSize * checkmarkShare;
    geometry.checkmarkX = geometry.avatarX + checkmarkInset;
    geometry.checkmarkY = geometry.avatarY + checkmarkInset;
    return geometry;
}

ChipLayout::DeleteButton ChipLayout::deleteButtonFor(const Input &input, qreal containerWidth)
{
    // the render object, inside the Ink's padding (see the header), and what its padding
    // leaves of it (chip.dart:2387-2388)
    const qreal renderWidth = qMax(0.0, containerWidth - 2 * sideWidth);
    const qreal deflatedWidth = renderWidth - input.leftPadding - input.rightPadding;
    // the box of the delete icon's slot (chip.dart:1875-1878, 1895)
    const qreal slot = qMax(chipHeight - input.topPadding - input.bottomPadding,
                            input.labelHeight);
    // chip.dart:2403-2409
    const qreal accessibleWidth =
            qMin(deflatedWidth * 0.499, qMin(input.labelPadding + slot, 24.0 + slot / 2.0));

    // chip.dart:2389, 2410-2413, and the size of the render object (chip.dart:1887)
    DeleteButton button;
    if (input.mirrored) {
        button.x = sideWidth;
        button.width = qBound(0.0, input.leftPadding + accessibleWidth, renderWidth);
    } else {
        const qreal start = qBound(0.0, input.leftPadding + deflatedWidth - accessibleWidth,
                                   renderWidth);
        button.x = sideWidth + start;
        button.width = renderWidth - start;
    }
    return button;
}

ChipLayout::ChipLayout(QObject *parent) : QObject(parent)
{
    update();
}

void ChipLayout::update()
{
    Input input;
    input.labelWidth = m_labelWidth;
    input.labelHeight = m_labelHeight;
    input.hasLabel = m_hasLabel;
    input.hasAvatar = m_hasAvatar;
    input.showCheckmark = m_showCheckmark;
    input.avatarDrawer = m_avatarDrawer;
    input.deleteDrawer = m_deleteDrawer;
    input.leftPadding = m_leftPadding;
    input.topPadding = m_topPadding;
    input.rightPadding = m_rightPadding;
    input.bottomPadding = m_bottomPadding;
    input.labelPadding = labelPaddingFor(m_fontSizeRatio);
    input.densityDy = m_densityDy;
    input.mirrored = m_mirrored;
    const qreal implicitWidth = compute(input).width;
    input.maximumWidth = m_availableWidth;
    const Geometry geometry = compute(input);
    const Geometry old = m_geometry;
    m_geometry = geometry;
    const DeleteButton oldDeleteButton = m_deleteButton;
    m_deleteButton = deleteButtonFor(input, geometry.width);

    if (m_implicitWidth != implicitWidth) {
        m_implicitWidth = implicitWidth;
        emit implicitWidthChanged();
    }
    if (old.height != geometry.height)
        emit implicitHeightChanged();
    if (old.contentSize != geometry.contentSize)
        emit contentSizeChanged();
    if (old.labelX != geometry.labelX)
        emit labelXChanged();
    if (old.labelY != geometry.labelY)
        emit labelYChanged();
    if (old.labelWidth != geometry.labelWidth)
        emit labelRoomChanged();
    if (old.avatarX != geometry.avatarX)
        emit avatarXChanged();
    if (old.avatarY != geometry.avatarY)
        emit avatarYChanged();
    if (old.checkmarkX != geometry.checkmarkX)
        emit checkmarkXChanged();
    if (old.checkmarkY != geometry.checkmarkY)
        emit checkmarkYChanged();
    if (old.checkmarkSize != geometry.checkmarkSize)
        emit checkmarkSizeChanged();
    if (old.deleteX != geometry.deleteX)
        emit deleteXChanged();
    if (old.deleteY != geometry.deleteY)
        emit deleteYChanged();
    if (oldDeleteButton.x != m_deleteButton.x)
        emit deleteButtonXChanged();
    if (oldDeleteButton.width != m_deleteButton.width)
        emit deleteButtonWidthChanged();
}

} // namespace Material3
