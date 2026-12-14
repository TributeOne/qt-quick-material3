// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import Material3

// Gives the window its theme before anything is in it, as the window of an app declares it:
// the program makes the window in C++, where no declaration is.
QtObject {
    id: root

    required property bool dark
    required property string platform
    // not a Window: that is the class of the windows made in QML
    required property QtObject window

    Component.onCompleted: {
        root.window.Theme.brightness = root.dark ? Theme.Dark : Theme.Light;
        root.window.Theme.platform = root.platform === "ios" ? Theme.IOS : root.platform === "android" ? Theme.Android : root.platform === "linux" ? Theme.Linux : Theme.MacOS;
    }
}
