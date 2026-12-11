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
// A first stage. Built and compared with the original: off and on, enabled, settled, in
// the light theme, as the scene list_tile/switch shows it.
//
// Open:
// - the hovered, focused and pressed states: the radial reaction around the thumb, the
//   pressed thumb, the thumb and track colors of these states;
// - the disabled state (it takes no input, but looks enabled);
// - the motion of the thumb when toggled or dragged (it jumps);
// - icons and images in the thumb, and the source's color arguments;
// - the dark theme: the colors are roles of the color scheme and follow it, but they have
//   not been compared with the original.
//
// The control is the source's box: 60 wide, and 48 high where Theme.tapTargetSize is
// Theme.Padded (ios, android), 40 where it is Theme.ShrinkWrap (the desktop)
// (switch.dart:564-593). The source's Switch has no label; text is not drawn and names
// the control for assistive technology. Toggling by tap, drag and the Space key, the role
// and the checked state come from QtQuick.Templates.Switch.
T.Switch {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitIndicatorWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitIndicatorHeight + topPadding + bottomPadding)

    // The template says this itself only while an assistive technology is listening
    Accessible.name: control.text
    Accessible.checkable: true
    Accessible.checked: control.checked

    indicator: SwitchIndicator {
        x: control.leftPadding + (control.availableWidth - width) / 2
        y: control.topPadding + (control.availableHeight - height) / 2
        checked: control.checked
        mirrored: control.mirrored
        // switch.dart:579-580
        padded: control.Theme.tapTargetSize === Theme.Padded
    }
}
