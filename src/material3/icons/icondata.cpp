// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see icondata.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "icondata.h"

#include "icontable_p.h"

#include <QtQml/qqmlinfo.h>
#include <QtGui/QFontDatabase>
#include <QtCore/QByteArray>
#include <QtCore/QFile>
#include <QtCore/QSet>
#include <QtCore/QString>
#include <QtCore/QStringView>

#include <algorithm>
#include <string_view>

using namespace Qt::StringLiterals;

namespace Material3 {

static const IconTable::Entry *find(QStringView name, const IconTable::Entry *entries, int count,
                                    const char *const *nameChunks)
{
    const auto nameOf = [nameChunks](const IconTable::Entry &entry) {
        return std::string_view(nameChunks[entry.nameChunk] + entry.nameOffset, entry.nameLength);
    };
    // The names of the table are ASCII. A character outside of Latin-1 becomes '?', which
    // is in no name, so no other spelling is taken for a name.
    const QByteArray latin1 = name.toLatin1();
    const std::string_view key(latin1.constData(), size_t(latin1.size()));
    const IconTable::Entry *end = entries + count;
    const IconTable::Entry *entry = std::lower_bound(
            entries, end, key,
            [nameOf](const IconTable::Entry &e, std::string_view k) { return nameOf(e) < k; });
    return entry != end && nameOf(*entry) == key ? entry : nullptr;
}

static const IconTable::Entry *findIcon(QStringView name)
{
    return find(name, IconTable::entries, IconTable::entryCount, IconTable::nameChunks);
}

static const IconTable::Entry *findSymbol(QStringView name)
{
    return find(name, SymbolTable::entries, SymbolTable::entryCount, SymbolTable::nameChunks);
}

static constexpr QLatin1StringView filledSuffix("_filled");

// The name without the suffix of its style, which a name of the source ends in
static QStringView withoutStyle(QStringView name)
{
    for (const QLatin1StringView suffix : { "_outlined"_L1, "_rounded"_L1, "_sharp"_L1 }) {
        if (name.endsWith(suffix))
            return name.chopped(suffix.size());
    }
    return name;
}

// The icon of the source's set. A name that is none and ends in _filled is the icon without
// that ending, whose regular style is the filled one.
static const IconTable::Entry *iconOf(QStringView name)
{
    const IconTable::Entry *entry = findIcon(name);
    if (!entry && name.endsWith(filledSuffix))
        entry = findIcon(name.chopped(filledSuffix.size()));
    return entry;
}

namespace {

struct Drawn
{
    const IconTable::Entry *entry = nullptr;
    // of the symbols' fonts, else of the icons'
    bool symbol = false;
    bool filled = false;
};

} // namespace

static Drawn symbolOf(QStringView name)
{
    const auto lookUp = [](QStringView symbol) {
        const IconTable::Entry *entry = findSymbol(symbol);
        return entry ? entry : findSymbol(withoutStyle(symbol));
    };
    // the style goes first: play_circle_filled_outlined is play_circle, filled
    const QStringView base = findSymbol(name) ? name : withoutStyle(name);
    const bool filled = base.endsWith(filledSuffix);
    if (filled) {
        if (const IconTable::Entry *entry = lookUp(base.chopped(filledSuffix.size())))
            return { entry, true, true };
    }
    const IconTable::Entry *entry = lookUp(base);
    return { entry, true, filled || (entry && entry->fontFile == 1) };
}

static bool hasSymbolFonts()
{
    static const bool has = [] {
        const QStringList families = IconData::symbolFontFamilies();
        return !families.value(0).isEmpty() && !families.value(1).isEmpty();
    }();
    return has;
}

// What draws a name
static Drawn drawn(const QString &name, bool rounded)
{
    if (rounded && !name.isEmpty()) {
        if (hasSymbolFonts()) {
            if (const Drawn symbol = symbolOf(name); symbol.entry)
                return symbol;
        }
        // the round font of the icons, whatever the style in the name
        QStringView base = withoutStyle(name);
        if (base.endsWith(filledSuffix) && !findIcon(base))
            base.chop(filledSuffix.size());
        if (const IconTable::Entry *entry = findIcon(base.toString() + "_rounded"_L1))
            return { entry };
    }
    return { iconOf(name) };
}

// The fonts are resources of the module (part.cmake); each is drawn by the family name the
// font database reports for it, which is not written down here. The list has a place for
// every file of the table, in its order.
static QString addIconFont(QLatin1StringView file)
{
    const int id = QFontDatabase::addApplicationFont(":/qt/qml/Material3/icons/"_L1 + file);
    const QString family = id < 0 ? QString() : QFontDatabase::applicationFontFamilies(id).value(0);
    if (family.isEmpty()) {
        qWarning("Material3: the icon font %s could not be loaded, its icons are not drawn",
                 file.data());
    }
    return family;
}

static QStringList addIconFonts()
{
    QStringList families;
    families.reserve(IconTable::fontFileCount);
    for (int i = 0; i < IconTable::fontFileCount; ++i)
        families += addIconFont(QLatin1StringView(IconTable::fontFiles[i]));
    return families;
}

static QStringList addSymbolFonts()
{
    static constexpr QLatin1StringView files[] = { "MaterialSymbolsRounded-Outline.ttf"_L1,
                                                   "MaterialSymbolsRounded-Filled.ttf"_L1 };
    if (!QFile::exists(":/qt/qml/Material3/icons/"_L1 + files[0])) {
        qWarning("Material3: built without Material Symbols Rounded (the CMake option "
                 "MATERIAL3_SYMBOLS_ROUNDED), the round font of Material Icons draws instead");
        return { QString(), QString() };
    }
    return { addIconFont(files[0]), addIconFont(files[1]) };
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

QStringList IconData::symbolFontFamilies()
{
    static const QStringList families = addSymbolFonts();
    return families;
}

QString IconData::fontFamily(const QString &name, bool rounded)
{
    const Drawn icon = drawn(name, rounded);
    if (!icon.entry)
        return QString();
    return icon.symbol ? symbolFontFamilies().value(icon.filled ? 1 : 0)
                       : fontFamilies().value(icon.entry->fontFile);
}

QStringList IconData::names()
{
    static const QStringList names = [] {
        QStringList list;
        list.reserve(IconTable::entryCount);
        for (int i = 0; i < IconTable::entryCount; ++i) {
            const IconTable::Entry &entry = IconTable::entries[i];
            list += QString::fromLatin1(IconTable::nameChunks[entry.nameChunk] + entry.nameOffset,
                                        entry.nameLength);
        }
        return list;
    }();
    return names;
}

bool IconData::contains(const QString &name, bool rounded)
{
    return drawn(name, rounded).entry != nullptr;
}

char32_t IconData::codePoint(const QString &name, bool rounded)
{
    const IconTable::Entry *entry = drawn(name, rounded).entry;
    return entry ? char32_t(entry->codePoint) : U'\0';
}

QString IconData::glyph(const QString &name, bool rounded)
{
    const IconTable::Entry *entry = drawn(name, rounded).entry;
    if (!entry)
        return QString();
    // String.fromCharCode(icon.codePoint) (flutter: widgets/icon.dart:331); a code point
    // beyond the Basic Multilingual Plane would be a surrogate pair here
    const char32_t codePoint = entry->codePoint;
    return QString::fromUcs4(&codePoint, 1);
}

bool IconData::matchTextDirection(const QString &name)
{
    const IconTable::Entry *entry = iconOf(name);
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
