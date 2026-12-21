// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the layout of its ListTile, the render object
// _RenderListTile (list_tile.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "listtilelayout.h"

#include <QtCore/QtMinMax>

namespace Material3 {

qreal ListTileLayout::defaultTileHeight(bool isThreeLine, bool hasSubtitle, bool dense,
                                        const VisualDensity &visualDensity)
{
    qreal height;
    if (isThreeLine)
        height = dense ? 76.0 : 88.0; // list_tile.dart:1503
    else if (hasSubtitle)
        height = dense ? 64.0 : 72.0; // list_tile.dart:1504
    else
        height = dense ? 48.0 : 56.0; // list_tile.dart:1505
    return visualDensity.baseSizeAdjustment().y() + height; // list_tile.dart:1500-1501
}

ListTileLayout::Geometry ListTileLayout::compute(const Input &input)
{
    Geometry geometry;
    const qreal tileWidth = input.tileWidth;
    // _effectiveHorizontalTitleGap (list_tile.dart:1413)
    const qreal titleGap = input.horizontalTitleGap + input.visualDensity.horizontal() * 2.0;

    // list_tile.dart:1589-1591
    const qreal titleStart = input.hasLeading
            ? qMax(input.minLeadingWidth, input.leadingWidth) + titleGap
            : 0.0;
    // list_tile.dart:1593-1595
    const qreal adjustedTrailingWidth = input.hasTrailing
            ? qMax(input.trailingWidth + titleGap, 32.0)
            : 0.0;
    geometry.titleStart = titleStart;
    geometry.adjustedTrailingWidth = adjustedTrailingWidth;
    // list_tile.dart:1597-1599. A width below 0 is no width: constraints cannot be
    // negative in the source.
    geometry.textWidth = qMax(0.0, tileWidth - titleStart - adjustedTrailingWidth);
    // list_tile.dart:1632, 1665
    geometry.textX = input.mirrored ? adjustedTrailingWidth : titleStart;

    const qreal targetTileHeight = input.minTileHeight; // list_tile.dart:1509
    const qreal titleHeight = input.titleHeight;
    if (!input.hasSubtitle) {
        // list_tile.dart:1611-1612
        geometry.tileHeight = qMax(targetTileHeight,
                                   titleHeight + 2.0 * input.minVerticalPadding);
        geometry.titleY = (geometry.tileHeight - titleHeight) / 2.0;
    } else {
        const qreal subtitleHeight = input.subtitleHeight;
        // list_tile.dart:1620-1625: the title's target stays where it is at every density,
        // the subtitle's moves by 2v. With targetsFollowDensity a tile of two lines has the
        // title's at 32 + v and the subtitle's at 52 + 3v (dense 28 + v, 48 + 3v): the middle
        // of the two moves by 2v, as the middle of the tile does (decision 0030).
        const qreal vertical = input.visualDensity.vertical();
        const bool follow = input.targetsFollowDensity && !input.isThreeLine;
        const qreal targetTitleY = (input.isThreeLine ? (input.dense ? 22.0 : 28.0)
                                                      : (input.dense ? 28.0 : 32.0))
                + (follow ? vertical : 0.0) - input.titleBaseline;
        const qreal targetSubtitleY = (input.isThreeLine ? (input.dense ? 42.0 : 48.0)
                                                         : (input.dense ? 48.0 : 52.0))
                + vertical * (follow ? 3.0 : 2.0) - input.subtitleBaseline;
        // The title and the subtitle must not overlap: they move apart by the same
        // distance (list_tile.dart:1626-1630)
        const qreal halfOverlap = qMax(targetTitleY + titleHeight - targetSubtitleY, 0.0) / 2.0;
        const qreal idealTitleY = targetTitleY - halfOverlap;
        const qreal idealSubtitleY = targetSubtitleY + halfOverlap;
        // Where either of them cannot keep the smallest padding to the top or the bottom
        // edge, the texts are stacked between the paddings (list_tile.dart:1631-1634)
        const bool compact = idealTitleY < input.minVerticalPadding
                || idealSubtitleY + subtitleHeight + input.minVerticalPadding > targetTileHeight;
        // list_tile.dart:1637-1648
        geometry.subtitleY = compact ? input.minVerticalPadding + titleHeight : idealSubtitleY;
        geometry.tileHeight = compact
                ? 2.0 * input.minVerticalPadding + titleHeight + subtitleHeight
                : targetTileHeight;
        geometry.titleY = compact ? input.minVerticalPadding : idealTitleY;
    }

    // ListTileTitleAlignment.threeLine: at the top of a tile of three lines, centered in
    // every other one (list_tile.dart:140-148, 163-164)
    const auto yOffset = [&](qreal childHeight) {
        return input.isThreeLine ? input.minVerticalPadding
                                 : (geometry.tileHeight - childHeight) / 2.0;
    };
    if (input.hasLeading) {
        // list_tile.dart:1668-1676
        geometry.leadingX = input.mirrored ? tileWidth - input.leadingWidth : 0.0;
        geometry.leadingY = yOffset(input.leadingHeight);
    }
    if (input.hasTrailing) {
        // list_tile.dart:1678-1686
        geometry.trailingX = input.mirrored ? 0.0 : tileWidth - input.trailingWidth;
        geometry.trailingY = yOffset(input.trailingHeight);
    }
    return geometry;
}

void ListTileLayout::arrange(QQuickItem *content, QQuickItem *leading, QQuickItem *title,
                             QQuickItem *subtitle, QQuickItem *trailing)
{
    QQuickItem *last = nullptr;
    for (QQuickItem *item : { leading, title, subtitle, trailing }) {
        if (!item || item->parentItem() != content)
            continue;
        if (last)
            item->stackAfter(last);
        last = item;
    }

    m_leading = leading;
    m_title = title;
    m_subtitle = subtitle;
    m_trailing = trailing;
    place(nullptr);
}

void ListTileLayout::place(const Geometry *old)
{
    // Read anew for each value: an item with another width can have another height, which
    // comes back here as an input
    const Geometry &now = m_geometry;
    if (m_title && (!old || old->textWidth != now.textWidth))
        m_title->setWidth(now.textWidth);
    if (m_subtitle && (!old || old->textWidth != now.textWidth))
        m_subtitle->setWidth(now.textWidth);
    const auto move = [&](const QPointer<QQuickItem> &item, qreal Geometry::*x, qreal Geometry::*y) {
        if (item && (!old || old->*x != now.*x))
            item->setX(now.*x);
        if (item && (!old || old->*y != now.*y))
            item->setY(now.*y);
    };
    // Not an item that is about to go: the tile has none there, and arrange() comes next
    if (m_hasLeading)
        move(m_leading, &Geometry::leadingX, &Geometry::leadingY);
    if (m_hasTrailing)
        move(m_trailing, &Geometry::trailingX, &Geometry::trailingY);
    move(m_title, &Geometry::textX, &Geometry::titleY);
    move(m_subtitle, &Geometry::textX, &Geometry::subtitleY);
}

ListTileLayout::ListTileLayout(QObject *parent)
    : QObject(parent)
{
    update();
}

void ListTileLayout::update()
{
    Input input;
    input.tileWidth = m_tileWidth;
    input.hasLeading = m_hasLeading;
    input.leadingWidth = m_leadingWidth;
    input.leadingHeight = m_leadingHeight;
    input.hasTrailing = m_hasTrailing;
    input.trailingWidth = m_trailingWidth;
    input.trailingHeight = m_trailingHeight;
    input.titleHeight = m_titleHeight;
    input.titleBaseline = m_titleBaseline;
    input.hasSubtitle = m_hasSubtitle;
    input.subtitleHeight = m_subtitleHeight;
    input.subtitleBaseline = m_subtitleBaseline;
    input.isThreeLine = m_isThreeLine;
    input.dense = m_dense;
    input.visualDensity = m_visualDensity;
    input.horizontalTitleGap = m_horizontalTitleGap;
    input.minVerticalPadding = m_minVerticalPadding;
    input.minLeadingWidth = m_minLeadingWidth;
    input.minTileHeight = m_minTileHeight;
    input.mirrored = m_mirrored;
    input.targetsFollowDensity = m_targetsFollowDensity;
    const qreal oldDefaultTileHeight = m_defaultTileHeight;
    const Geometry old = m_geometry;
    m_defaultTileHeight = defaultTileHeight(m_isThreeLine, m_hasSubtitle, m_dense,
                                            m_visualDensity);
    m_geometry = compute(input);

    if (m_defaultTileHeight != oldDefaultTileHeight)
        emit defaultTileHeightChanged();
    if (m_geometry.tileHeight != old.tileHeight)
        emit tileHeightChanged();
    if (m_geometry.textX != old.textX)
        emit textXChanged();
    if (m_geometry.textWidth != old.textWidth)
        emit textWidthChanged();
    if (m_geometry.titleY != old.titleY)
        emit titleYChanged();
    if (m_geometry.subtitleY != old.subtitleY)
        emit subtitleYChanged();
    if (m_geometry.leadingX != old.leadingX)
        emit leadingXChanged();
    if (m_geometry.leadingY != old.leadingY)
        emit leadingYChanged();
    if (m_geometry.trailingX != old.trailingX)
        emit trailingXChanged();
    if (m_geometry.trailingY != old.trailingY)
        emit trailingYChanged();
    if (m_geometry.titleStart != old.titleStart)
        emit titleStartChanged();
    if (m_geometry.adjustedTrailingWidth != old.adjustedTrailingWidth)
        emit adjustedTrailingWidthChanged();
    place(&old);
}

} // namespace Material3
