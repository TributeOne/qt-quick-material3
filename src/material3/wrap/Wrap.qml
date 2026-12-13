// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): its Wrap
// (widgets/basic.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// Children side by side, and in a further line where the width is used up: the source's Wrap
// (flutter: widgets/basic.dart:6080), for a row of buttons for example:
//
//     Wrap {
//         width: parent.width
//         spacing: 8
//
//         TextButton { text: qsTr("Accept") }
//         TextButton { text: qsTr("Search again") }
//     }
//
// spacing is between the children of a line and runSpacing between the lines, both 0. Qt's Flow
// has one spacing for both, so the buttons of two lines, which have their room around them
// already, stand too far apart.
//
// Each child keeps its size; a line is as high as its highest child, and the children stand at its
// top. One that is not visible, or has no width or height, has no place. Without a width of its
// own the Wrap is one line. In a mirrored layout (LayoutMirroring) the lines begin on the right.
//
// forceLayout() places the children at once. It is needed where a model only moves rows of a
// Repeater, which Qt does not tell (childlayout.h), and to read a size before the next frame.
//
// Known deviations from the source: a child wider than the Wrap is not made narrower, and the
// implicit width counts the spacing, which the source leaves out (rendering/wrap.dart:528-539).
// Not ported: direction, alignment, runAlignment, crossAxisAlignment, verticalDirection,
// clipBehavior.
WrapLayout {
    id: root

    mirrored: root.LayoutMirroring.enabled
}
