// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see texttheme.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "texttheme.h"
#include "texttheme_p.h"

#include <QtCore/QMutex>

#include <algorithm>
#include <iterator>

namespace Material3 {

// One empty theme for all: a default-constructed value, as QML makes them before a
// property is assigned, allocates nothing.
TextTheme::TextTheme()
{
    static const TextTheme empty(new TextThemeData);
    d = empty.d;
}

TextTheme::TextTheme(TextThemeData *data)
    : d(data)
{
}

TextTheme::TextTheme(const TextTheme &other) = default;
TextTheme &TextTheme::operator=(const TextTheme &other) = default;
TextTheme::~TextTheme() = default;

TextStyle TextTheme::style(Style style) const
{
    return d->styles[style];
}

TextStyle TextTheme::emphasized(Style style) const
{
    const TextThemeData *data = d.constData();
    if (!data->emphasizedMade.loadAcquire()) {
        static QBasicMutex mutex;
        const QMutexLocker locker(&mutex);
        if (!data->emphasizedMade.loadRelaxed()) {
            for (int i = 0; i < StyleCount; ++i)
                data->emphasized[i] = emphasizedStyle(data->styles[i], i);
            data->emphasizedMade.storeRelease(1);
        }
    }
    return data->emphasized[style];
}

// The emphasized styles follow from the fifteen (emphasizedStyle()), so themes with equal
// styles have equal emphasized ones, made or not.
bool TextTheme::equals(const TextTheme &other) const
{
    if (d == other.d)
        return true;
    return std::equal(std::begin(d->styles), std::end(d->styles), std::begin(other.d->styles));
}

} // namespace Material3
