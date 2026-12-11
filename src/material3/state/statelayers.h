// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the values below are the opacities its components'
// defaults are generated with (generated/*_defaults_m3.g.dart). The source has no class
// that names them; the grouping and the names are this project's.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The singleton StateLayers: the opacity of the layer a component draws over itself, in
// its content color, while it is hovered, focused or pressed, and the opacities of a
// disabled component. Each value is cited with one line of the source; the source writes
// the number out wherever a component uses it, and filled_button_defaults_m3.g.dart stands
// for the others. C++ code reads the same constants: Material3::StateLayers::hoverOpacity.
//
// These are the values most components use, not all of them. A control is ported from its
// own defaults file and takes a value from here only where that file has the same number.
// Known to differ at the pinned version:
// - the outlined icon button: focused 0.08 (outlined_icon_button_defaults_m3.g.dart:62, 72)
// - the search bar: no layer when focused (search_bar_defaults_m3.g.dart:41)
// - the slider and the range slider: one overlay of 0.12 for the dragged thumb
//   (range_slider_defaults_m3.g.dart:50), and 0.1, 0.08, 0.1 as here for the slider
//   (slider_defaults_m3.g.dart:55-61)
// - the switch: the disabled selected thumb is the color surface at full opacity, and the
//   disabled unselected track takes its 0.12 of surfaceContainerHighest, not of onSurface
//   (switch_defaults_m3.g.dart:20, 57)
// - the disabled fill of a filled text field: 0.04 (input_decorator_defaults_m3.g.dart:39)
//
// There is no opacity for a dragged component: no defaults of Material 3 in the source use
// one besides the slider's above.
class StateLayers : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal hoverOpacity MEMBER hoverOpacity CONSTANT FINAL)
    Q_PROPERTY(qreal focusOpacity MEMBER focusOpacity CONSTANT FINAL)
    Q_PROPERTY(qreal pressedOpacity MEMBER pressedOpacity CONSTANT FINAL)
    Q_PROPERTY(qreal disabledContentOpacity MEMBER disabledContentOpacity CONSTANT FINAL)
    Q_PROPERTY(qreal disabledContainerOpacity MEMBER disabledContainerOpacity CONSTANT FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    static constexpr qreal hoverOpacity = 0.08; // filled_button_defaults_m3.g.dart:50
    static constexpr qreal focusOpacity = 0.1; // filled_button_defaults_m3.g.dart:53
    static constexpr qreal pressedOpacity = 0.1; // filled_button_defaults_m3.g.dart:47

    // The opacity of the text and the icon of a disabled component, in the color onSurface
    // (filled_button_defaults_m3.g.dart:38)
    static constexpr qreal disabledContentOpacity = 0.38;
    // The opacity of the fill and of the outline of a disabled component, in the color
    // onSurface (filled_button_defaults_m3.g.dart:29, outlined_button_defaults_m3.g.dart:103)
    static constexpr qreal disabledContainerOpacity = 0.12;
};

} // namespace Material3
