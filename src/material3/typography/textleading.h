// SPDX-License-Identifier: BSD-3-Clause
// Derived from Skia at the revision 8df24be6 the engine of the Flutter framework 3.47.9 is
// built with (https://skia.googlesource.com/skia, see cmake/SourcePin.cmake): the rules of
// its paragraph layout for the height of a line and the place of the glyphs in it. Run.h
// and Run.cpp below mean modules/skparagraph/src/Run.h and Run.cpp there;
// qquicktext.cpp means src/quick/items/qquicktext.cpp of Qt Declarative 6.11.3.
// Copyright 2019 Google LLC (Skia). Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtGui/QFont>
#include <QtCore/QObject>

namespace Material3 {

// The singleton TextLeading: what a text item of the style needs to lay out its lines as
// the source does. The style's Label uses it; a control that draws text with a Text item
// of its own sets the same four properties:
//
//     Text {
//         font: style.font
//         lineHeightMode: Text.FixedHeight
//         lineHeight: style.pixelLineHeight
//         topPadding: TextLeading.topPadding(font, lineHeight, verticalAlignment)
//         bottomPadding: TextLeading.bottomPadding(font, lineHeight, verticalAlignment)
//     }
//
// The source's styles spread what a line has beyond the font's ascent and descent evenly
// above and below the glyphs, and take away evenly what it lacks
// (TextLeadingDistribution.even, typography_defaults_m3.g.dart:20; Run.cpp:71-76). The
// baseline of the first line lies
//
//     (lineHeight - (ascent + descent)) / 2 + ascent
//
// below the top of the text (Run.h:499-500), and each further one a line height lower.
//
// Qt Quick puts the glyphs of a line at its top and all the rest below them. It does two
// more things with a fixed line height, both with the font's height rounded up to whole
// pixels (qquicktext.cpp:1371-1377): an item whose
// line is lower than the font is made higher by the whole pixels it lacks (:1048), and a
// text that is aligned to the center or the bottom of its item is aligned as if its last
// line were as high as the font (:2624). The two paddings undo all of it: the glyphs move
// to where the source has them, and the implicit height is the line height times the
// number of lines. With a line lower than the font the glyphs reach above and below the
// item, as they do in the source.
//
// The metrics are those of the font the system draws with, also when that is not the
// family asked for, and are read once per font.
class TextLeading : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit TextLeading(QObject *parent = nullptr);

    // The height of a line in pixels for a font size and the source's height, the multiple
    // of the font size: their product rounded to whole pixels, as the source's layout
    // rounds the height of every line (Run.h:483-485).
    Q_INVOKABLE static qreal pixelLineHeight(qreal fontSize, qreal lineHeight);

    // The paddings of a text item with the font and the fixed line height pixelLineHeight.
    // verticalAlignment is the item's own (Text.AlignTop, Text.AlignVCenter,
    // Text.AlignBottom). 0 when pixelLineHeight is not above 0.
    Q_INVOKABLE static qreal topPadding(const QFont &font, qreal pixelLineHeight,
                                        int verticalAlignment = Qt::AlignTop);
    Q_INVOKABLE static qreal bottomPadding(const QFont &font, qreal pixelLineHeight,
                                           int verticalAlignment = Qt::AlignTop);
};

} // namespace Material3
