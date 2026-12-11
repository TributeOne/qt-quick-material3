// SPDX-License-Identifier: BSD-3-Clause

// The window that shows one scene. This is the host of the plain build, which
// knows no style: platform and theme only reach the scene as properties, and
// the font family reaches nothing.

import QtQuick

Window {
    id: host

    required property string fontFamily
    required property string platform
    required property string theme
}
