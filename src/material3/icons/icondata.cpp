// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages), see icondata.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "icondata.h"

#include "icontable_p.h"

#include <QtQml/qqmlinfo.h>
#include <QtGui/QFontDatabase>
#include <QtCore/QByteArray>
#include <QtCore/QSet>
#include <QtCore/QString>

#include <algorithm>
#include <string_view>

using namespace Qt::StringLiterals;

namespace Material3 {

static std::string_view nameOf(const IconTable::Entry &entry)
{
    return {IconTable::nameChunks[entry.nameChunk] + entry.nameOffset, entry.nameLength};
}

static const IconTable::Entry *find(const QString &name)
{
    // The names of the table are ASCII. A character outside of Latin-1 becomes '?', which
    // is in no name, so no other spelling is taken for a name.
    const QByteArray latin1 = name.toLatin1();
    const std::string_view key(latin1.constData(), size_t(latin1.size()));
    const IconTable::Entry *end = IconTable::entries + IconTable::entryCount;
    const IconTable::Entry *entry = std::lower_bound(
            IconTable::entries, end, key,
            [](const IconTable::Entry &e, std::string_view k) { return nameOf(e) < k; });
    return entry != end && nameOf(*entry) == key ? entry : nullptr;
}

// The fonts are resources of the module (part.cmake); each is drawn by the family name the
// font database reports for it, which is not written down here. The list has a place for
// every file of the table, in its order.
static QStringList addIconFonts()
{
    QStringList families;
    families.reserve(IconTable::fontFileCount);
    for (int i = 0; i < IconTable::fontFileCount; ++i) {
        const QLatin1StringView file(IconTable::fontFiles[i]);
        const int id = QFontDatabase::addApplicationFont(":/qt/qml/Material3/icons/"_L1 + file);
        const QString family = id < 0 ? QString()
                                      : QFontDatabase::applicationFontFamilies(id).value(0);
        if (family.isEmpty()) {
            qWarning("Material3: the icon font %s could not be loaded, its icons are not drawn",
                     IconTable::fontFiles[i]);
        }
        families += family;
    }
    return families;
}

IconData::IconData(QObject *parent)
    : QObject(parent)
{
}

QStringList IconData::fontFamilies()
{
    static const QStringList families = addIconFonts();
    return families;
}

QString IconData::fontFamily(const QString &name)
{
    const IconTable::Entry *entry = find(name);
    return entry ? fontFamilies().value(entry->fontFile) : QString();
}

QStringList IconData::names()
{
    static const QStringList names = [] {
        QStringList list;
        list.reserve(IconTable::entryCount);
        for (int i = 0; i < IconTable::entryCount; ++i) {
            const std::string_view name = nameOf(IconTable::entries[i]);
            list += QString::fromLatin1(name.data(), qsizetype(name.size()));
        }
        return list;
    }();
    return names;
}

bool IconData::contains(const QString &name)
{
    return find(name) != nullptr;
}

char32_t IconData::codePoint(const QString &name)
{
    const IconTable::Entry *entry = find(name);
    return entry ? char32_t(entry->codePoint) : U'\0';
}

QString IconData::glyph(const QString &name)
{
    const IconTable::Entry *entry = find(name);
    if (!entry)
        return QString();
    // String.fromCharCode(icon.codePoint) (flutter: widgets/icon.dart:331); a code point
    // beyond the Basic Multilingual Plane would be a surrogate pair here
    const char32_t codePoint = entry->codePoint;
    return QString::fromUcs4(&codePoint, 1);
}

bool IconData::matchTextDirection(const QString &name)
{
    const IconTable::Entry *entry = find(name);
    return entry && entry->matchTextDirection;
}

void IconData::warnUnknownName(QObject *item, const QString &name)
{
    // QML objects live in the thread of their engine; one set for the usual single engine
    static QSet<QString> warned;
    if (warned.contains(name))
        return;
    warned.insert(name);
    qmlWarning(item) << "there is no icon named \"" << name << "\"";
}

} // namespace Material3
