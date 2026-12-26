// SPDX-License-Identifier: BSD-3-Clause

pragma Singleton
import QtQuick
import Material3

// What a part of the style that is written in QML makes when a component of Material 3
// Expressive first moves, and nothing an app uses: the component is here once for all of
// them, since a component of Material 3, which moves by durations and curves, would carry it
// for nothing (as ButtonParts has what a button makes when it first needs it).
QtObject {
    // A number that a spring moves (springmotion.h)
    readonly property Component motion: Component {
        SpringMotion {}
    }
}
