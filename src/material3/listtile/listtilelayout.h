// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the layout of its ListTile, the render object
// _RenderListTile (list_tile.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "density/visualdensity.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtCore/QObject>
#include <QtCore/QPointer>

namespace Material3 {

// The layout of a list tile: where the title, the subtitle and the items before and after
// them stand, and how high the tile is. A helper of ListTile and SwitchListTile
// (ListTileContent.qml), not an interface for apps.
//
// The rules are those of _RenderListTile._computeSizes (list_tile.dart:1545-1694), as a
// function of numbers: compute(). The object around it is what QML binds to; it computes
// again whenever an input changes, and each result tells of its own changes only, so that
// a text whose width is a result and whose height is an input makes no binding loop.
//
// Everything is in the coordinates of the tile's content, the box inside the content
// padding (list_tile.dart:1010-1013).
class ListTileLayout : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal tileWidth MEMBER m_tileWidth WRITE setTileWidth NOTIFY inputChanged FINAL)
    Q_PROPERTY(bool hasLeading MEMBER m_hasLeading WRITE setHasLeading NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal leadingWidth MEMBER m_leadingWidth WRITE setLeadingWidth
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal leadingHeight MEMBER m_leadingHeight WRITE setLeadingHeight
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(bool hasTrailing MEMBER m_hasTrailing WRITE setHasTrailing
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal trailingWidth MEMBER m_trailingWidth WRITE setTrailingWidth
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal trailingHeight MEMBER m_trailingHeight WRITE setTrailingHeight
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal titleHeight MEMBER m_titleHeight WRITE setTitleHeight
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal titleBaseline MEMBER m_titleBaseline WRITE setTitleBaseline
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(bool hasSubtitle MEMBER m_hasSubtitle WRITE setHasSubtitle
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal subtitleHeight MEMBER m_subtitleHeight WRITE setSubtitleHeight
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal subtitleBaseline MEMBER m_subtitleBaseline WRITE setSubtitleBaseline
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(bool isThreeLine MEMBER m_isThreeLine WRITE setIsThreeLine
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(bool dense MEMBER m_dense WRITE setDense NOTIFY inputChanged FINAL)
    Q_PROPERTY(Material3::VisualDensity visualDensity MEMBER m_visualDensity
               WRITE setVisualDensity NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal horizontalTitleGap MEMBER m_horizontalTitleGap WRITE setHorizontalTitleGap
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal minVerticalPadding MEMBER m_minVerticalPadding WRITE setMinVerticalPadding
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal minLeadingWidth MEMBER m_minLeadingWidth WRITE setMinLeadingWidth
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(qreal minTileHeight MEMBER m_minTileHeight WRITE setMinTileHeight
               NOTIFY inputChanged FINAL)
    Q_PROPERTY(bool mirrored MEMBER m_mirrored WRITE setMirrored NOTIFY inputChanged FINAL)
    Q_PROPERTY(bool targetsFollowDensity MEMBER m_targetsFollowDensity
               WRITE setTargetsFollowDensity NOTIFY inputChanged FINAL)

    Q_PROPERTY(qreal defaultTileHeight READ defaultTileHeight NOTIFY defaultTileHeightChanged FINAL)
    Q_PROPERTY(qreal tileHeight READ tileHeight NOTIFY tileHeightChanged FINAL)
    Q_PROPERTY(qreal textX READ textX NOTIFY textXChanged FINAL)
    Q_PROPERTY(qreal textWidth READ textWidth NOTIFY textWidthChanged FINAL)
    Q_PROPERTY(qreal titleY READ titleY NOTIFY titleYChanged FINAL)
    Q_PROPERTY(qreal subtitleY READ subtitleY NOTIFY subtitleYChanged FINAL)
    Q_PROPERTY(qreal leadingX READ leadingX NOTIFY leadingXChanged FINAL)
    Q_PROPERTY(qreal leadingY READ leadingY NOTIFY leadingYChanged FINAL)
    Q_PROPERTY(qreal trailingX READ trailingX NOTIFY trailingXChanged FINAL)
    Q_PROPERTY(qreal trailingY READ trailingY NOTIFY trailingYChanged FINAL)
    Q_PROPERTY(qreal titleStart READ titleStart NOTIFY titleStartChanged FINAL)
    Q_PROPERTY(qreal adjustedTrailingWidth READ adjustedTrailingWidth NOTIFY adjustedTrailingWidthChanged
               FINAL)
    QML_ELEMENT

public:
    // What the layout is computed from. The defaults are those of Material 3.
    struct Input
    {
        // The width of the tile's content: the tile takes all the width it is given
        // (list_tile.dart:1552)
        qreal tileWidth = 0.0;

        // The items before and after the texts, with the sizes they have
        bool hasLeading = false;
        qreal leadingWidth = 0.0;
        qreal leadingHeight = 0.0;
        bool hasTrailing = false;
        qreal trailingWidth = 0.0;
        qreal trailingHeight = 0.0;

        // The title at the width of textWidth: its height, and how far the baseline of its
        // first line is below its top. A tile without a title has an empty box in its
        // place (list_tile.dart:937), both 0. For an item in place of the text (the
        // tile's titleContent) the baseline is its baselineOffset, or its height where it
        // has none, as the source asks the widget for its baseline and takes its height
        // without one (list_tile.dart:1630-1633).
        qreal titleHeight = 0.0;
        qreal titleBaseline = 0.0;

        // The same of the subtitle (a text or the tile's subtitleContent), if there is one
        bool hasSubtitle = false;
        qreal subtitleHeight = 0.0;
        qreal subtitleBaseline = 0.0;

        bool isThreeLine = false;
        bool dense = false;
        VisualDensity visualDensity;
        qreal horizontalTitleGap = 16.0; // list_tile.dart:1035
        qreal minVerticalPadding = 8.0; // generated/list_tile_defaults_m3.g.dart:15
        qreal minLeadingWidth = 24.0; // generated/list_tile_defaults_m3.g.dart:14
        // The source's minTileHeight where it is set, otherwise defaultTileHeight() of
        // this input (list_tile.dart:1509)
        qreal minTileHeight = 56.0;

        // The direction of the text runs from right to left (list_tile.dart:1614-1617)
        bool mirrored = false;

        // A deviation from the source (decision 0030): the baseline targets of a tile of two
        // lines follow the vertical density v, the title's at 32 + v and the subtitle's at
        // 52 + 3v (dense 28 + v and 48 + 3v). The source keeps the title's at 32 (28) and
        // moves the subtitle's by 2v (list_tile.dart:1620-1625) in a tile that moves by 4v
        // (list_tile.dart:1500-1505), which leaves the texts v below the place they have at
        // the density 0, 2 lower at -2. The native lines of Apple's system font are lower
        // than the source's, and with them that shows: the tile sets it where native lines
        // are in effect for its title, and the texts keep their place against the tile's
        // middle at every density. Tiles of one and three lines, the rule against overlap
        // and the stacking of texts that do not fit stay the source's.
        bool targetsFollowDensity = false;
    };

    struct Geometry
    {
        qreal tileHeight = 0.0;
        // Both texts begin at textX and are textWidth wide: the room between the leading
        // and the trailing item
        qreal textX = 0.0;
        qreal textWidth = 0.0;
        qreal titleY = 0.0;
        qreal subtitleY = 0.0; // 0 without a subtitle
        qreal leadingX = 0.0; // both 0 without a leading item
        qreal leadingY = 0.0;
        qreal trailingX = 0.0; // both 0 without a trailing item
        qreal trailingY = 0.0;
        // What the leading item and the trailing item take of the width, with their gaps
        // (list_tile.dart:1589-1595)
        qreal titleStart = 0.0;
        qreal adjustedTrailingWidth = 0.0;
    };

    // _RenderListTile._defaultTileHeight (list_tile.dart:1499-1507)
    static qreal defaultTileHeight(bool isThreeLine, bool hasSubtitle, bool dense,
                                   const VisualDensity &visualDensity);
    // _RenderListTile._computeSizes (list_tile.dart:1545-1694) with the title alignment
    // ListTileTitleAlignment.threeLine, the default of Material 3 (list_tile.dart:980-985)
    static Geometry compute(const Input &input);

    explicit ListTileLayout(QObject *parent = nullptr);

    // The items the tile has now, null where there is none: the ones before and after the
    // texts, and the ones in place of a text.
    //
    // From now on they get their places here, now and whenever these change: the ones before
    // and after the texts keep their size, the others get the width of the texts and keep
    // their height. Not by a Binding for each value, which every tile would have, also the
    // many that show nothing but a text. An item that is not given any more keeps what it has.
    //
    // Those that are children of content are put in the order of the source's slots, for the
    // Tab key and for assistive technology, whichever came first: leading, title, subtitle,
    // trailing (_RenderListTile.children, list_tile.dart:1346)
    Q_INVOKABLE void arrange(QQuickItem *content, QQuickItem *leading, QQuickItem *title,
                             QQuickItem *subtitle, QQuickItem *trailing);

    void setTileWidth(qreal value) { set(m_tileWidth, value); }
    void setHasLeading(bool value) { setHas(m_hasLeading, value); }
    void setLeadingWidth(qreal value) { set(m_leadingWidth, value); }
    void setLeadingHeight(qreal value) { set(m_leadingHeight, value); }
    void setHasTrailing(bool value) { setHas(m_hasTrailing, value); }
    void setTrailingWidth(qreal value) { set(m_trailingWidth, value); }
    void setTrailingHeight(qreal value) { set(m_trailingHeight, value); }
    void setTitleHeight(qreal value) { set(m_titleHeight, value); }
    void setTitleBaseline(qreal value) { set(m_titleBaseline, value); }
    void setHasSubtitle(bool value) { set(m_hasSubtitle, value); }
    void setSubtitleHeight(qreal value) { set(m_subtitleHeight, value); }
    void setSubtitleBaseline(qreal value) { set(m_subtitleBaseline, value); }
    void setIsThreeLine(bool value) { set(m_isThreeLine, value); }
    void setDense(bool value) { set(m_dense, value); }
    void setVisualDensity(const VisualDensity &value) { set(m_visualDensity, value); }
    void setHorizontalTitleGap(qreal value) { set(m_horizontalTitleGap, value); }
    void setMinVerticalPadding(qreal value) { set(m_minVerticalPadding, value); }
    void setMinLeadingWidth(qreal value) { set(m_minLeadingWidth, value); }
    void setMinTileHeight(qreal value) { set(m_minTileHeight, value); }
    void setMirrored(bool value) { set(m_mirrored, value); }
    void setTargetsFollowDensity(bool value) { set(m_targetsFollowDensity, value); }

    qreal defaultTileHeight() const { return m_defaultTileHeight; }
    qreal tileHeight() const { return m_geometry.tileHeight; }
    qreal textX() const { return m_geometry.textX; }
    qreal textWidth() const { return m_geometry.textWidth; }
    qreal titleY() const { return m_geometry.titleY; }
    qreal subtitleY() const { return m_geometry.subtitleY; }
    qreal leadingX() const { return m_geometry.leadingX; }
    qreal leadingY() const { return m_geometry.leadingY; }
    qreal trailingX() const { return m_geometry.trailingX; }
    qreal trailingY() const { return m_geometry.trailingY; }
    qreal titleStart() const { return m_geometry.titleStart; }
    qreal adjustedTrailingWidth() const { return m_geometry.adjustedTrailingWidth; }

signals:
    void inputChanged();
    void defaultTileHeightChanged();
    void tileHeightChanged();
    void textXChanged();
    void textWidthChanged();
    void titleYChanged();
    void subtitleYChanged();
    void leadingXChanged();
    void leadingYChanged();
    void trailingXChanged();
    void trailingYChanged();
    void titleStartChanged();
    void adjustedTrailingWidthChanged();

private:
    template<typename T>
    void set(T &member, const T &value)
    {
        if (member == value)
            return;
        member = value;
        emit inputChanged();
        update();
    }
    // An item that was given before it was told to be there is placed now, also where its
    // place is the 0 that stands for none
    void setHas(bool &member, bool value)
    {
        if (member == value)
            return;
        set(member, value);
        place(nullptr);
    }
    void update();
    // Places the items where that differs from the old geometry, or all of them without one
    void place(const Geometry *old);

    qreal m_tileWidth = 0.0;
    bool m_hasLeading = false;
    qreal m_leadingWidth = 0.0;
    qreal m_leadingHeight = 0.0;
    bool m_hasTrailing = false;
    qreal m_trailingWidth = 0.0;
    qreal m_trailingHeight = 0.0;
    qreal m_titleHeight = 0.0;
    qreal m_titleBaseline = 0.0;
    bool m_hasSubtitle = false;
    qreal m_subtitleHeight = 0.0;
    qreal m_subtitleBaseline = 0.0;
    bool m_isThreeLine = false;
    bool m_dense = false;
    VisualDensity m_visualDensity;
    qreal m_horizontalTitleGap = Input().horizontalTitleGap;
    qreal m_minVerticalPadding = Input().minVerticalPadding;
    qreal m_minLeadingWidth = Input().minLeadingWidth;
    qreal m_minTileHeight = Input().minTileHeight;
    bool m_mirrored = false;
    bool m_targetsFollowDensity = false;

    qreal m_defaultTileHeight = 0.0;
    Geometry m_geometry;

    QPointer<QQuickItem> m_leading;
    QPointer<QQuickItem> m_title;
    QPointer<QQuickItem> m_subtitle;
    QPointer<QQuickItem> m_trailing;
};

} // namespace Material3
