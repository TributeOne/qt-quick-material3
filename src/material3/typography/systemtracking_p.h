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
// Core Text, once for a size. The two are the same only where a point is a pixel, as on iOS and
// macOS by default: HarfBuzz adds the spacing for the size in points (qharfbuzzng.cpp:693).
class SystemTracking
{
public:
    // What to add to the letter spacing of a font with these families at this size in pixels.
    // 0 for every font but Apple's system font, and when the measuring gives no clear answer.
    static qreal correction(const QStringList &families, int pixelSize);

    enum Added { Nothing = 0, ByFont = 1, ByShaper = 2, Both = 3, Unknown = 4 };
    // What is in the width of a glyph as drawn: its own width, and the spacings that Core Text
    // and the shaper add for the size
    static Added addedTo(qreal own, qreal byFont, qreal byShaper, qreal drawn);
};

} // namespace Material3
