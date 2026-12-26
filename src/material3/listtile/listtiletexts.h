// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the colors of the texts of its ListTile and their
// animation (list_tile.dart); and from the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): the animation of its AnimatedDefaultTextStyle
// (widgets/implicit_animations.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// With Material 3 Expressive, which the Material library does not have for its ListTile:
// which spring of the motion scheme fades the colors, from Material's library for Jetpack
// Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/ListItem.kt). Copyright 2022 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md.
//
// Material 3 Expressive (docs/decisions/0032): when the theme around the texts has that level
// at the moment their colors begin a way, the share of the way from the colors shown to those
// of the state is the default effects spring's, with the numbers of Springs for
// Theme.motionScheme, kept between 0 and 1, in the place of the 200 ms (compose material3:
// ListItem.kt:1503, 1518-1536, where a list item's content color goes by that spring when it
// is enabled, selected or dragged, or no longer). Colors that change on their way go on from
// the colors shown, from rest, and by a spring when the way before was a spring's. The colors
// at the ends are the source's. With Material 3 no spring is made.

#pragma once

#include "typography/textstyle.h"

#include <QtCore/QPointer>
#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>
#include <QtGui/QColor>

#include <memory>
#include <vector>

namespace Material3 {

class ListTileLabel;

// The item that ListTileContent is, with the colors its title and its subtitle show at a
// moment, and nothing an app uses.
//
// When the tile is selected or enabled, or no longer, both colors go over to the new ones in
// kThemeChangeDuration, linearly (list_tile.dart:933-937, 949-953). A change on the way goes on
// from the colors shown then, again in the whole time, and one back to the same colors changes
// nothing (flutter: widgets/implicit_animations.dart:376-399).
//
// Whether a change is one to fade is decided when the frame after it is prepared
// (updatePolish()), so that the changes of one step count together in whatever order they
// come: that frame still shows the old colors, as the source's first one does. Shown at once is
// - what is there before the tile is first drawn, as the source's first build
// - the change of a row that gets another title or subtitle in the same step, or that a view
//   with reuseItems gives to another index (reused()): the row shows something else then, not
//   something that was selected. The view is looked for when a tile first asks for a fade, so a
//   tile at rest knows nothing of it. A ListView tells isCurrentItem after reused(): a row that
//   never faded before, takes another index and becomes the current one in one step, and has
//   the same texts, fades all the same.
// - the change of a tile that nobody sees
// - any other change of the colors (theme, textColor, selectedColor), also on the way, which
//   ends there. This is different from the source, which fades these too.
//
// What fades is made for the fade and goes with it, on the one clock of motion/motionclock.h.
class ListTileTexts : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(QString title READ title WRITE setTitle NOTIFY titleChanged FINAL)
    Q_PROPERTY(QString subtitle READ subtitle WRITE setSubtitle NOTIFY subtitleChanged FINAL)
    Q_PROPERTY(bool selected READ isSelected WRITE setSelected NOTIFY selectedChanged FINAL)
    // The colors of a disabled tile, in one that is not disabled (ListTile.dimmed)
    Q_PROPERTY(bool dimmed READ isDimmed WRITE setDimmed NOTIFY dimmedChanged FINAL)
    // The color of both texts, and that of a selected tile; not valid, which textColor is by
    // default, each text has the color of its style
    Q_PROPERTY(QColor textColor READ textColor WRITE setTextColor NOTIFY colorsChanged FINAL)
    Q_PROPERTY(QColor selectedColor READ selectedColor WRITE setSelectedColor NOTIFY colorsChanged
               FINAL)
    Q_PROPERTY(QColor disabledColor READ disabledColor WRITE setDisabledColor NOTIFY colorsChanged
               FINAL)
    // The color of the icons in the tile, and what they show (list_tile.dart:856-880): as
    // textColor and the color of the texts, but a change is there at once
    Q_PROPERTY(QColor iconColor READ iconColor WRITE setIconColor NOTIFY iconColorChanged FINAL)
    Q_PROPERTY(QColor effectiveIconColor READ effectiveIconColor NOTIFY effectiveIconColorChanged
               FINAL)
    // The colors of the styles
    Q_PROPERTY(QColor titleStyleColor READ titleStyleColor WRITE setTitleStyleColor
               NOTIFY colorsChanged FINAL)
    Q_PROPERTY(QColor subtitleStyleColor READ subtitleStyleColor WRITE setSubtitleStyleColor
               NOTIFY colorsChanged FINAL)
    // The style of a Label before or after the texts (ListTile.leadingAndTrailingTextStyle)
    Q_PROPERTY(Material3::TextStyle leadingAndTrailingStyle READ leadingAndTrailingStyle WRITE
               setLeadingAndTrailingStyle NOTIFY leadingAndTrailingStyleChanged FINAL)
    // What the texts show now
    Q_PROPERTY(QColor titleColor READ titleColor NOTIFY titleColorChanged FINAL)
    Q_PROPERTY(QColor subtitleColor READ subtitleColor NOTIFY subtitleColorChanged FINAL)
    // What assistive technology is told of the two texts. On iOS the name is both, as the
    // source's merged semantics have it; a description is only a hint there, which comes late
    // or never (Qt 6.11.3: quiaccessibilityelement.mm:93-101). Elsewhere the subtitle is the
    // description of the title. What an app sets itself wins: the tiles only bind to these.
    Q_PROPERTY(QString toldName READ toldName NOTIFY toldChanged FINAL)
    Q_PROPERTY(QString toldDescription READ toldDescription NOTIFY toldChanged FINAL)
    // Whether the tile tells what iOS needs, its kind too: Qt makes nothing of a list item
    // there (quiaccessibilityelement.mm:179-200). Set by tests only.
    Q_PROPERTY(bool toldAsOnIos READ isToldAsOnIos WRITE setToldAsOnIos NOTIFY toldChanged FINAL)
    QML_ELEMENT

public:
    static constexpr double fadeDuration = 200.0; // kThemeChangeDuration (constants.dart:39)

    explicit ListTileTexts(QQuickItem *parent = nullptr);
    ~ListTileTexts() override;

    QString title() const { return m_title; }
    void setTitle(const QString &title);
    QString subtitle() const { return m_subtitle; }
    void setSubtitle(const QString &subtitle);
    bool isSelected() const { return m_selected; }
    void setSelected(bool selected);
    bool isDimmed() const { return m_dimmed; }
    void setDimmed(bool dimmed);
    QColor textColor() const { return m_textColor; }
    void setTextColor(const QColor &color) { setColor(m_textColor, color); }
    QColor selectedColor() const { return m_selectedColor; }
    void setSelectedColor(const QColor &color) { setColor(m_selectedColor, color); }
    QColor iconColor() const { return m_iconColor; }
    void setIconColor(const QColor &color);
    QColor effectiveIconColor() const { return m_effectiveIconColor; }
    QColor disabledColor() const { return m_disabledColor; }
    void setDisabledColor(const QColor &color) { setColor(m_disabledColor, color); }
    QColor titleStyleColor() const { return m_titleStyleColor; }
    void setTitleStyleColor(const QColor &color) { setColor(m_titleStyleColor, color); }
    QColor subtitleStyleColor() const { return m_subtitleStyleColor; }
    void setSubtitleStyleColor(const QColor &color) { setColor(m_subtitleStyleColor, color); }

    TextStyle leadingAndTrailingStyle() const { return m_leadingAndTrailingStyle; }
    void setLeadingAndTrailingStyle(const TextStyle &style);

    QColor titleColor() const { return m_shown.title; }
    QColor subtitleColor() const { return m_shown.subtitle; }

    QString toldName() const;
    QString toldDescription() const { return m_toldAsOnIos ? QString() : m_subtitle; }
    bool isToldAsOnIos() const { return m_toldAsOnIos; }
    void setToldAsOnIos(bool told);

    // The items before and after the texts now: each that is a Label gets a ListTileLabel
    Q_INVOKABLE void styleLabels(QQuickItem *leading, QQuickItem *trailing);

    // Each Icon in the tile now, null for anything else: it has the tile's icon color as its
    // themeColor (IconTheme.merge, list_tile.dart:1014-1015) until it is not given any more
    Q_INVOKABLE void tintIcons(QQuickItem *leading, QQuickItem *trailing, QQuickItem *title,
                               QQuickItem *subtitle);

signals:
    void iconColorChanged();
    void effectiveIconColorChanged();
    void leadingAndTrailingStyleChanged();
    void titleChanged();
    void subtitleChanged();
    void selectedChanged();
    void dimmedChanged();
    void colorsChanged();
    void titleColorChanged();
    void subtitleColorChanged();
    void toldChanged();

protected:
    void componentComplete() override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    void updatePolish() override;

private slots:
    void beginAnew();

private:
    struct Colors
    {
        QColor title;
        QColor subtitle;
        bool operator==(const Colors &other) const
        {
            return title == other.title && subtitle == other.subtitle;
        }
    };
    class Fade;

    void setColor(QColor &color, const QColor &newColor);
    Colors colors() const;
    void show(const Colors &colors);
    void settle();
    void changeState();
    void updateIconColor();
    void showFade();

    QString m_title;
    QString m_subtitle;
    QColor m_textColor;
    QColor m_selectedColor;
    QColor m_disabledColor;
    QColor m_iconColor;
    QColor m_effectiveIconColor;
    QColor m_titleStyleColor;
    QColor m_subtitleStyleColor;
    Colors m_shown;
    std::unique_ptr<Fade> m_fade;
    TextStyle m_leadingAndTrailingStyle;
    // none in a tile without a Label there
    std::vector<std::unique_ptr<ListTileLabel>> m_labels;
    // none in a tile without an Icon
    std::vector<QPointer<QQuickItem>> m_icons;
    bool m_selected = false;
    bool m_dimmed = false;
#ifdef Q_OS_IOS
    bool m_toldAsOnIos = true;
#else
    bool m_toldAsOnIos = false;
#endif
    // Until the next frame is prepared: what is shown is there for the first time, and a
    // change of the state waits for its decision
    bool m_new = true;
    bool m_stateChanged = false;
};

} // namespace Material3
