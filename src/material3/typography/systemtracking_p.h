// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtCore/QStringList>

namespace Material3 {

// The spacing Apple's system font has for a size, and how to draw without it. The inside of
// TextStyle.
//
// The system font of iOS and macOS brings a spacing for every size, in its table 'trak': at 16
// pixels every glyph is 0.31 pixels narrower, at 32 pixels 0.41 wider. The source draws without
// it: its engine turns it off (Skia, the revision of flutter 3.47.9:
// src/utils/mac/SkCTFontCreateExactCopy.cpp, add_notrak_attr). Qt draws with it, and
// twice: Core Text's advances have it (Qt 6.11.3: qfontengine_coretext.mm:950-958), and HarfBuzz
// adds it again (hb-ot-shape.cc:216-218). No font feature turns it off there.
//
// So the letter spacing of a font gets what takes both away. Which of the two a Qt adds is
// measured once in a program, so that this stays right when they mend it. The rest is asked of
// Core Text, once for a size. The two copies need not be the same: Core Text adds the spacing
// for the size in pixels, HarfBuzz for the size in points that Qt gives the font
// (qharfbuzzng.cpp:693). A point is not a pixel there: Qt 6.11.3 on macOS gives a font of 16
// pixels 12 points (QFontInfo, with the platform plugins cocoa and offscreen alike), and the
// spacing for 12 is none, where the one for 16 is -0.31. So the size in points is asked of
// QFontInfo once, and each copy is measured for its own size.
//
// Theme's nativeTracking draws the font as Core Text alone does: its own spacing for the size
// in pixels once, and nothing of the source's letter spacing (nativeCorrection()).
class SystemTracking
{
public:
    // What to add to the letter spacing of a font with these families at this size in pixels.
    // 0 for every font but Apple's system font, and when the measuring gives no clear answer.
    static qreal correction(const QStringList &families, int pixelSize);

    // What to add to the letter spacing of a font with these families at this size in pixels so
    // that it is drawn as Core Text alone draws it, the font's own spacing once: Theme's
    // nativeTracking. 0 for every font but Apple's system font, and when the measuring gives
    // no clear answer.
    static qreal nativeCorrection(const QStringList &families, int pixelSize);

    // Whether nativeCorrection() draws the font's own spacing once for these families: the
    // system font, in a Qt whose spacings the measuring could tell (canDrawOnce()). Where not,
    // a style with nativeTracking is the one without it.
    static bool drawsNatively(const QStringList &families);

    // Whether the first of these families is Apple's system font, the one font the two
    // corrections are for, and the native lines of TextStyle (decision 0030). Always false off
    // Apple's systems.
    static bool isSystemFont(const QStringList &families);

    enum Added { Nothing = 0, ByFont = 1, ByShaper = 2, Both = 3, Unknown = 4 };
    // What is in the width of a glyph as drawn: its own width, and the spacings that Core Text
    // and the shaper add for the size
    static Added addedTo(qreal own, qreal byFont, qreal byShaper, qreal drawn);
    // What to add so that a glyph that has what is added is drawn with the font's own spacing
    // at the size in pixels, byFont, exactly once: the shaper's copy taken away where both are
    // drawn, the font's added where none is. byShaper is the spacing for the size the shaper
    // is given, in points. Unknown: 0.
    static qreal drawnOnce(Added added, qreal byFont, qreal byShaper);
    // Whether a Qt that adds this can draw the spacing once: not when the measuring gave no
    // clear answer, as then what Qt draws is not known
    static bool canDrawOnce(Added added);
};

} // namespace Material3
