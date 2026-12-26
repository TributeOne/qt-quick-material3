// SPDX-License-Identifier: BSD-3-Clause

// The window that shows one scene. This is the host of the build with the
// Material3 style: the style's own ApplicationWindow, with the theme set on
// the window itself before the scene is created. Items inherit Theme down the
// item tree from the window, and a popup inherits it from its window when it
// opens, so the window is the one place that reaches both.

import QtQuick
import QtQuick.Controls
import Material3

ApplicationWindow {
    id: host

    // Empty for the platform's own family.
    required property string fontFamily
    // For a series: "expressive" or "standard". Empty leaves the theme's own.
    property string motionScheme
    required property string platform
    // For a series: "expressive" is Material 3 Expressive. Empty leaves the theme's own.
    property string styleVariant
    required property string theme

    Theme.brightness: host.theme === "dark" ? Theme.Dark : Theme.Light
    Theme.fontFamily: host.fontFamily
    Theme.motionScheme: host.motionScheme === "expressive" ? Theme.ExpressiveMotion : host.motionScheme === "standard" ? Theme.StandardMotion : undefined
    Theme.platform: host.platform === "ios" ? Theme.IOS : host.platform === "android" ? Theme.Android : host.platform === "linux" ? Theme.Linux : Theme.MacOS
    Theme.styleVariant: host.styleVariant === "expressive" ? Theme.Material3Expressive : undefined
}
