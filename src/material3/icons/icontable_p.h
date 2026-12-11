// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtCore/qtypes.h>

// The table of icon names, defined in icontable.cpp, which is generated from the source's
// icons.dart and the .codepoints lists of the icon fonts (tools/icons/gen_icons.py). Not
// part of the API: use IconData.
namespace Material3 {
namespace IconTable {

// One constant of the source's class Icons. The name is nameLength characters at
// nameChunks[nameChunk] + nameOffset, not terminated. The glyph is codePoint in the font
// file fontFiles[fontFile]: a code point means a glyph in that file only. Eight bytes, no
// pointer: the table lies in read-only memory and needs no relocation when the program
// starts.
struct Entry
{
    quint32 codePoint : 21;
    quint32 matchTextDirection : 1;
    quint32 nameChunk : 3;
    quint32 nameLength : 7;
    quint16 nameOffset;
    quint16 fontFile;
};

// the names of the font files, resources of the module beside this part's files
extern const char *const fontFiles[];
extern const int fontFileCount;
extern const char *const nameChunks[];
// sorted by name, in the order of std::string_view
extern const Entry entries[];
extern const int entryCount;

} // namespace IconTable
} // namespace Material3
