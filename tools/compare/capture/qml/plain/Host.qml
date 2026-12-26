// SPDX-License-Identifier: BSD-3-Clause

// The window that shows one scene. This is the host of the plain build, which
// knows no style: platform and theme only reach the scene as properties, and
// the font family, the motion scheme and the style variant reach nothing.

import QtQuick

Window {
    id: host

    required property string fontFamily
    property string motionScheme
    required property string platform
    property string styleVariant
    required property string theme
}
