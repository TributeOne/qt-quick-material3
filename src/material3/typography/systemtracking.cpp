// SPDX-License-Identifier: BSD-3-Clause
#include "systemtracking_p.h"

#include <QtCore/QtMath>

#ifdef Q_OS_DARWIN
#include <QtGui/QFont>
#include <QtGui/QFontInfo>
#include <QtGui/QTextLayout>
#include <QtCore/QBasicMutex>
#include <QtCore/QHash>
#include <QtCore/QMutexLocker>

#include <CoreText/CoreText.h>
#endif

namespace Material3 {

SystemTracking::Added SystemTracking::addedTo(qreal own, qreal byFont, qreal byShaper, qreal drawn)
{
    // Qt's widths are 64ths of a pixel. Farther from all four something else is in the width. The
    // nearest counts: where the two spacings are for different sizes they may nearly cancel.
    const qreal tolerance = 0.03;
    Added nearest = Unknown;
    qreal least = tolerance;
    for (const Added added : { Nothing, ByFont, ByShaper, Both }) {
        const qreal width = own + (added & ByFont ? byFont : 0) + (added & ByShaper ? byShaper : 0);
        const qreal distance = qAbs(drawn - width);
        if (distance < least) {
            least = distance;
            nearest = added;
        }
    }
    return nearest;
}

#ifdef Q_OS_DARWIN

namespace {

struct Advance
{
    qreal own = 0; // the outline's
    qreal spacing = 0; // what the font adds for the size
};

// Of an n in the system font, in ems. The spacing is the same for all glyphs.
Advance advanceAt(qreal size)
{
    Advance advance;
    const CTFontRef font = CTFontCreateUIFontForLanguage(kCTFontUIFontSystem, size, nullptr);
    if (!font)
        return advance;
    const UniChar letter = 'n';
    CGGlyph glyph = 0;
    // Core Graphics knows the outlines and not the spacing
    const CGFontRef outlines = CTFontCopyGraphicsFont(font, nullptr);
    int units = 0;
    if (outlines && CTFontGetGlyphsForCharacters(font, &letter, &glyph, 1)
        && CGFontGetGlyphAdvances(outlines, &glyph, 1, &units)) {
        advance.own = qreal(units) / CGFontGetUnitsPerEm(outlines);
        advance.spacing = CTFontGetAdvancesForGlyphs(font, kCTFontOrientationHorizontal, &glyph,
                                                     nullptr, 1) / size - advance.own;
    }
    if (outlines)
        CFRelease(outlines);
    CFRelease(font);
    return advance;
}

// The font of bodyMedium. A size or a shape of a font that Qt has not used yet costs more than all
// the rest here, and this one it needs in any case.
QFont measuredFont(const QString &family)
{
    QFont font(family);
    font.setPixelSize(14);
    font.setVariableAxis("opsz", 17);
    return font;
}

// The size in points Qt has for a font of one pixel, which is what the shaper is given. Asked of
// a font and not of the screen: QT_FONT_DPI changes only the screen's.
qreal pointsPerPixel(const QFont &font)
{
    const qreal points = QFontInfo(font).pointSizeF();
    return points > 0 ? points / font.pixelSize() : 1;
}

// Which spacings this Qt adds
SystemTracking::Added addedByQt(const QFont &font, qreal pointsPerPixel)
{
    const int size = font.pixelSize();
    const int count = 20; // no kerning between two n
    QTextLayout layout(QString(count, u'n'), font);
    layout.beginLayout();
    const QTextLine line = layout.createLine();
    layout.endLayout();
    const Advance advance = advanceAt(size);
    return SystemTracking::addedTo(advance.own * size, advance.spacing * size,
                                   advanceAt(size * pointsPerPixel).spacing * size,
                                   line.naturalTextWidth() / count);
}

} // namespace

qreal SystemTracking::correction(const QStringList &families, int pixelSize)
{
    // The name Qt has for the system font
    static const QString systemFamily = QStringLiteral(".AppleSystemUIFont");
    if (pixelSize <= 0 || families.isEmpty() || families.first() != systemFamily)
        return 0;

    // A window that is being resized may go through many sizes
    static QBasicMutex mutex;
    static QHash<int, qreal> kept;
    static const QFont measured = measuredFont(systemFamily);
    static const qreal points = pointsPerPixel(measured);
    static const SystemTracking::Added added = addedByQt(measured, points);
    const QMutexLocker locker(&mutex);
    if (added == Nothing || added == Unknown)
        return 0;
    const auto found = kept.constFind(pixelSize);
    if (found != kept.constEnd())
        return *found;
    qreal spacing = 0;
    if (added & ByFont)
        spacing += advanceAt(pixelSize).spacing;
    if (added & ByShaper)
        spacing += advanceAt(pixelSize * points).spacing;
    const qreal correction = -spacing * pixelSize;
    if (kept.size() >= 1024)
        kept.clear();
    kept.insert(pixelSize, correction);
    return correction;
}

#else

qreal SystemTracking::correction(const QStringList &, int)
{
    return 0;
}

#endif

} // namespace Material3
