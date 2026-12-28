// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the DataCell of its DataTable
// (data_table.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A cell in a DataRow of a DataTable: the source's DataCell (data_table.dart:290), with its names.
// DataTable.qml has the whole.
//
// - text: what is in it, in the table's dataTextStyle. content is an item in place of it, the
//   source's child:
//
//       DataCell {
//           content: Switch {}
//       }
//
//   The cell makes the item its child and places it. It is as wide as its implicitWidth, or as the
//   width the app gave one that has none; an implicit width is made narrower where the column has
//   less room, and what reaches out of the cell is cut off. Assistive technology reads the item,
//   and Accessible.name of the cell where the app sets it: that is also what the cell adds to the
//   name of a row that reacts.
// - placeholder: the text says that there is nothing yet, and is lighter.
// - showEditIcon: a pencil after the text, in a numeric column before it. It says only that a tap
//   edits.
// - tapped(), doubleTapped(), longPressed(), pressed() and canceled(): the source's onTap,
//   onDoubleTap, onLongPress, onTapDown and onTapCancel. A cell with a handler for one of them
//   takes the taps itself: they do not select the row. With one for doubleTapped() a tap is
//   told 300 ms later, when no second one has come. The keyboard and assistive technology tap at
//   once, and have none of the others, as in the source (ink_well.dart:940-943).
//
// A cell belongs to the column with its number. The table hides one that has none, or whose column
// is hidden; one that the app hides leaves its place empty.
DataCellFrame {
    id: root

    property string text
    property bool placeholder: false

    labelItem: label

    // the button, which is there with the first handler, tells it then
    Accessible.role: Accessible.Cell
    Accessible.name: root.text
    Accessible.ignored: root.interactive

    Label {
        id: label

        readonly property color textColor: root.table?.dataTextColor ?? root.Theme.colorScheme.onSurface

        text: root.text
        textFormat: Text.PlainText
        visible: root.content === null
        font: root.table ? root.table.dataTextStyle.font : root.Theme.textTheme.bodyMedium.font
        lineHeight: root.table ? root.table.dataTextStyle.pixelLineHeight : root.Theme.textTheme.bodyMedium.pixelLineHeight
        // data_table.dart:1053
        color: root.placeholder ? Qt.alpha(label.textColor, 0.6) : label.textColor
        wrapMode: Text.Wrap
        horizontalAlignment: root.table?.mirrored && !label.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
        // the cell says it
        Accessible.ignored: true
    }
}
