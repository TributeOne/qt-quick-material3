// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its Switch (switch.dart) with the defaults of
// Material 3 (generated/switch_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The style's Switch: the source's Switch (switch.dart:132).
//
// Built: off and on, settled, enabled and disabled, in the light and the dark theme. Off
// and on, enabled, in the light theme are compared with the original (the scene
// list_tile/switch). A disabled switch takes no input and has the disabled colors of the
// source (generated/switch_defaults_m3.g.dart:19-24, 53-58, 87-92), without an opacity
// of its own (switch.dart:901, 1060-1061); see SwitchIndicator.qml.
//
// Open:
// - the hovered, focused and pressed states: the radial reaction around the thumb, the
//   pressed thumb, the thumb and track colors of these states;
// - the motion of the thumb when toggled or dragged (it jumps);
// - icons and images in the thumb, and the source's color arguments;
// - images of the original for the dark theme and the disabled states: the colors are
//   checked as values and pixels against the source's numbers, not against its images.
//
// The control is the source's box: 60 wide, and 48 high where Theme.tapTargetSize is
// Theme.Padded (ios, android), 40 where it is Theme.ShrinkWrap (the desktop)
// (switch.dart:564-593). The source's Switch has no label; text is not drawn and names
// the control for assistive technology. Toggling by tap, drag and the Space key, the role
// and the checked state come from QtQuick.Templates.Switch. Return and Enter toggle it as
// well: the source's ActivateIntent (flutter 3.47.9: widgets/toggleable.dart:117,
// widgets/app.dart:1265-1267, 1346-1348).
T.Switch {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitIndicatorWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitIndicatorHeight + topPadding + bottomPadding)

    // The template says this itself only while an assistive technology is listening
    Accessible.name: control.text
    Accessible.checkable: true
    Accessible.checked: control.checked

    // Return and Enter toggle it as Space does, which comes from the template: the source's
    // ActivateIntent (flutter 3.47.9: widgets/app.dart:1265-1267, 1346-1348, chosen at
    // 1392-1403)
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()

    indicator: SwitchIndicator {
        x: control.leftPadding + (control.availableWidth - width) / 2
        y: control.topPadding + (control.availableHeight - height) / 2
        checked: control.checked
        mirrored: control.mirrored
        // switch.dart:579-580
        padded: control.Theme.tapTargetSize === Theme.Padded
    }
}
