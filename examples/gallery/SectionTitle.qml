// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// The title of a section of a page: titleSmall, 16 above it, as wide as the column and
// wrapped. The counter gallery of the comparison finds the sections by these titles.
PageText {
    Layout.fillWidth: true
    Layout.topMargin: 16
    font: Theme.textTheme.titleSmall.font
    lineHeight: Theme.textTheme.titleSmall.pixelLineHeight
    wrapMode: Text.Wrap
}
