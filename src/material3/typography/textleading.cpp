// SPDX-License-Identifier: BSD-3-Clause
// Derived from Skia at the revision 8df24be6 the engine of the Flutter framework 3.47.9 is
// built with, see textleading.h, which also says what the short file names below mean.
// Copyright 2019 Google LLC (Skia). Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "textleading.h"

#include <QtGui/QFontMetricsF>
#include <QtCore/QHash>
#include <QtCore/QMutex>
#include <QtCore/QtMath>

#include <cmath>

namespace Material3 {

namespace {

struct FontHeights
{
    qreal ascent = 0.0;
    qreal descent = 0.0;
    // the font's height as Qt Quick takes it for a line: rounded up
    // (qquicktext.cpp:1374)
    int lineBox = 0;
};

struct Paddings
{
    qreal top = 0.0;
    qreal bottom = 0.0;
};

// The heights of the font the system draws with for font. Labels sit in every row of a
// list and ask whenever they are created or their font changes: the metrics of a font are
// read once and kept. An app has a handful of fonts; when there are more than a few
// hundred, something makes them up as it goes, and all are dropped.
FontHeights heightsOf(const QFont &font)
{
    static QBasicMutex mutex;
    static QHash<QFont, FontHeights> kept;
    const int maxKept = 256;

    const QMutexLocker locker(&mutex);
    const auto found = kept.constFind(font);
    if (found != kept.constEnd())
        return *found;

    // QFontMetricsF has the metrics of the font that is matched for the request, which is
    // what Qt Quick lays the line out with; a family the system lacks gives those of the
    // family drawn instead.
    const QFontMetricsF metrics(font);
    const FontHeights heights = { metrics.ascent(), metrics.descent(), qCeil(metrics.height()) };
    if (kept.size() >= maxKept)
        kept.clear();
    kept.insert(font, heights);
    return heights;
}

Paddings paddingsOf(const QFont &font, qreal pixelLineHeight, int verticalAlignment)
{
    if (!(pixelLineHeight > 0.0))
        return {};
    const FontHeights heights = heightsOf(font);

    // Run.cpp:74-76: half of what the line has beyond the font, above the glyphs; negative
    // when the line is lower than the font. A font's own leading drops out: the source
    // counts it into the font's height and puts half of it above the ascent
    // (Run.cpp:65-66, :72).
    const qreal shift = (pixelLineHeight - (heights.ascent + heights.descent)) / 2.0;

    // What Qt Quick takes the last line to be higher than it is, in whole pixels, cut off
    // as the int of qquicktext.cpp:1371 cuts it off
    const int offset = int(heights.lineBox - pixelLineHeight);
    // :1048, the item is made higher by it when the line is lower than the font
    const int excess = qMax(offset, 0);
    // :2624, an aligned text is moved by this part of it when the line is higher than the
    // font: not at all at the top, by half in the center, by all of it at the bottom
    const qreal part = verticalAlignment == Qt::AlignBottom ? 1.0
            : verticalAlignment == Qt::AlignVCenter ? 0.5
                                                    : 0.0;
    const qreal moved = part * qMin(offset, 0);

    // top + bottom is -excess: the item is as high as its lines
    return { shift + moved, -shift - moved - excess };
}

} // namespace

TextLeading::TextLeading(QObject *parent)
    : QObject(parent)
{
}

qreal TextLeading::pixelLineHeight(qreal fontSize, qreal lineHeight)
{
    // Run.cpp:71 multiplies in single precision, Run.h:484 rounds half away from zero
    return std::round(double(float(lineHeight) * float(fontSize)));
}

qreal TextLeading::topPadding(const QFont &font, qreal pixelLineHeight, int verticalAlignment)
{
    return paddingsOf(font, pixelLineHeight, verticalAlignment).top;
}

qreal TextLeading::bottomPadding(const QFont &font, qreal pixelLineHeight, int verticalAlignment)
{
    return paddingsOf(font, pixelLineHeight, verticalAlignment).bottom;
}

} // namespace Material3
