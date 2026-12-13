// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtQuick.Controls
import Material3

// Text that lies directly on the window, a little larger than text without a style: the
// style's Label, which has the color of the theme and the font of the window.
Label {
    font: Theme.textTheme.bodyMedium.copyWith(16).font
}
