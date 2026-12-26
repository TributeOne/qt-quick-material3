// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the layout and the defaults of its InputDecorator
// (input_decorator.dart, generated/input_decorator_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: which springs of the motion scheme move the label, the border,
// the hint and the prefix, and what a disabled border does, from Material's library for
// Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/internal/TextFieldImpl.kt and TextField.kt).
// Copyright 2022 The Android Open Source Project. Used under the Apache License, Version
// 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this
// project (BSD-3-Clause, see LICENSE).
//
// Short references: TFI is compose material3: internal/TextFieldImpl.kt.

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The inside of the style's TextField and MultilineTextField, and nothing an app uses: it may
// change with them at any time. It is what the source's InputDecorator puts around an input:
// the label that floats, the hint, the text before the input, the helper and the error text,
// the two icons, and the numbers the field needs to place its text and to draw its container.
// It fills the field and is told what the field knows (focused, hovered, empty, the paddings
// in effect); it does not know the field's type.
//
// Lengths along the line are counted from the start: the left edge, or the right edge when
// mirrored.
//
// Not ported, because nothing needs it yet: isDense, isCollapsed, suffixText, the counter,
// helperMaxLines and errorMaxLines, floatingLabelBehavior and
// floatingLabelAlignment (the defaults are ported: the label floats by itself, at the
// start), alignLabelWithHint, the icon outside the container.
//
// Differences from the source:
// - A change of direction in the middle of an animation. The source's controllers run
//   back along the way they came; the animations here start a new run from the value
//   reached. They agree whenever a run is not interrupted.
// - The border between two states (input_decorator.dart:249-254) starts from the border
//   of the old state in the source, also when the change before it was still under way;
//   here it starts from what is drawn at that moment.
//
// Material 3 Expressive (docs/decisions/0032). The source's InputDecorator has no form of that
// level. Compose's text field moves its label by the fast spatial spring of the motion
// scheme, the colors of the label and of the indicator and the opacity of a prefix by its
// fast effects spring, the indicator's thickness by the fast spatial spring, and the
// placeholder's opacity by the slow effects spring when an empty field gets the focus or a
// field without it is emptied and by the fast one otherwise (TFI:2036-2134). Here, when the
// theme around the field has that level at the moment one of these changes, with the numbers
// of Springs for Theme.motionScheme, each is its spring's from then on (sprung), from what is
// shown:
// - floatProgress, by which the source's label goes between its two places and sizes and the
//   gap of the outline opens: the fast spatial spring's, in the place of the 167 ms along
//   fastOutSlowIn. Nothing keeps it between 0 and 1 (TFI:1153, 1805): the label goes a
//   little beyond its place with the expressive scheme. The gap has no width below none.
// - borderWidth: the fast spatial spring's between 1 and 2, not below 0 (TFI:2133-2138).
// - the colors of the label and of the border: from the color that is shown to that of the
//   state by the share of the fast effects spring, between 0 and 1, with the source's
//   Color.lerp. A color that changes on its way goes on from the color shown and from rest;
//   Compose's keeps the velocity of each of its channels, in another color space.
// - the border of a disabled field, and of one that becomes enabled, has its color and its
//   width at once (TFI:2126-2141).
// - the hint's opacity: 1 with the focus, without it 1 in an empty field without a label
//   and 0 otherwise (TFI:2066-2070), by the slow or the fast effects spring, in the place of
//   the 20 ms. A field with a text does not show its hint, whatever its opacity: a focused
//   field that is emptied has it back at once, as in Compose, where the source's fades in.
// - the prefix's opacity: the fast effects spring's, in the place of the 167 ms.
// - a number that changes on its way goes on with the velocity it has.
// What stays the source's: every place, size and color at the ends, the hover over the fill,
// the shake of the label and the fade between the helper and the error text, which Compose
// does not move by its motion scheme. The first change under that level takes everything
// from what is shown and sends each spring to its end, also what the change is not about. A
// theme that goes back to Material 3 while a spring is on its way leaves the springs the
// field until all rest; then the durations have it again. The springs are made with the first
// change of that level (SpringParts); a field of Material 3 has none, and for it each of the
// six handlers below asks the level and returns.
Item {
    id: root

    property string labelText
    // The source's hintText
    property string hintText
    // A text before the input. Its item is made when there is one: few fields have it.
    property string prefixText
    property string helperText
    // Not empty: the field has an error (input_decorator.dart:2111)
    property string errorText
    // Names of icons, as Icon takes them
    property string prefixIcon
    property string suffixIcon
    property bool filled: false
    // An outline around the container; otherwise an underline
    property bool outlined: false
    property color fillColor: root.defaultFillColor
    property color hintColor: root.defaultHintColor

    // What the field tells: whether it has the focus, whether a mouse is over it, whether
    // it has no text
    property bool focused: false
    property bool hovered: false
    property bool empty: true
    property bool mirrored: false
    // The font and the line of the input, which the hint has too
    // (input_decorator.dart:2246-2251)
    property font inputFont
    property real inputLineHeight: root.Theme.textTheme.bodyLarge.pixelLineHeight
    // The height the input asks for, the lines of it that show
    property real inputHeight: root.inputLineHeight
    // Where the field has its text, from the start and from the end: its paddings in effect
    property real inputStart: root.startInset
    property real inputEnd: root.endInset
    // Whether the field that sets the properties has been made. An error text the field is
    // made with is no news: it neither shakes the label nor is announced.
    property bool completed: false

    // generated/input_decorator_defaults_m3.g.dart:38-41
    readonly property color defaultFillColor: !root.enabled ? root.withOpacity(root.colors.onSurface, 0.04) : root.colors.surfaceContainerHighest
    // generated/input_decorator_defaults_m3.g.dart:30-33
    readonly property color defaultHintColor: !root.enabled ? root.withOpacity(root.colors.onSurface, 0.38) : root.colors.onSurfaceVariant

    readonly property colorScheme colors: root.Theme.colorScheme
    readonly property bool hasLabel: root.labelText !== ""
    readonly property bool hasError: root.errorText !== ""
    readonly property bool hasPrefixIcon: root.prefixIcon !== ""
    readonly property bool hasSuffixIcon: root.suffixIcon !== ""
    // Hovered counts for an enabled field only (input_decorator.dart:2112); focused is taken
    // as it is (input_decorator.dart:2294), and a disabled item has no focus in Qt Quick
    readonly property bool hovering: root.hovered && root.enabled
    // input_decorator.dart:2011
    readonly property bool labelShouldWithdraw: !root.empty || (root.focused && root.enabled)
    // input_decorator.dart:2218-2220
    readonly property bool hasInlineLabel: !root.labelShouldWithdraw && root.hasLabel
    // Whether the hint is in the field's semantics: while it is shown
    // (input_decorator.dart:2386-2398), and beside a label only while the field has the
    // focus (input_decorator.dart:877-883)
    readonly property bool hintInSemantics: root.hintText !== "" && root.empty && !root.hasInlineLabel && (root.focused || !root.hasLabel)

    // _kTransitionDuration (input_decorator.dart:42), in milliseconds, and
    // _kTransitionCurve (input_decorator.dart:43): Curves.fastOutSlowIn, which is
    // Cubic(0.4, 0.0, 0.2, 1.0) and the same curve as Easings.legacy
    // (generated/motion_defaults_m3.g.dart:226)
    readonly property int transitionDuration: 167
    readonly property list<real> transitionCurve: Easings.legacy

    // The content padding of Material 3 (input_decorator.dart:2671 filled, :2684 not
    // filled, :2696 outlined) and what the text stands further in than it
    // (input_decorator.dart:2702-2709: the outline's gap padding, input_border.dart:334, or
    // _kInputExtraPadding, input_decorator.dart:51)
    readonly property real contentPaddingStart: root.outlined || root.filled ? 12 : 0
    readonly property real contentPaddingEnd: root.outlined || root.filled ? 12 : 0
    readonly property real contentPaddingTop: root.outlined ? 20 : 8
    readonly property real contentPaddingBottom: root.outlined ? 12 : 8
    readonly property real inputGap: root.outlined || root.filled ? 4 : 0

    // The slot of an icon: kMinInteractiveDimension in both directions, changed by the
    // density (input_decorator.dart:2517-2525, :2557-2565)
    readonly property real iconSlotWidth: root.Theme.visualDensity.adjustedWidth(root.Theme.minInteractiveDimension)
    readonly property real iconSlotHeight: root.Theme.visualDensity.adjustedHeight(root.Theme.minInteractiveDimension)
    // input_decorator.dart:2495
    readonly property real iconSize: 24
    // prefixToInputGap, inputToSuffixGap (input_decorator.dart:743-744)
    readonly property real iconToInputGap: 4

    // Where the input begins and ends in a field that does not set its own paddings
    // (input_decorator.dart:1025-1037)
    readonly property real startInset: (root.hasPrefixIcon ? root.iconSlotWidth + root.iconToInputGap : root.contentPaddingStart + root.inputGap) + root.prefixWidth
    readonly property real endInset: root.hasSuffixIcon ? root.iconSlotWidth + root.iconToInputGap : root.contentPaddingEnd + root.inputGap

    // input_decorator.dart:860
    readonly property real densityOffset: root.Theme.visualDensity.baseSizeAdjustment.y
    // The room above the input for the floated label of a field with an underline: 4, the
    // gap, and the floated label's font, both scaled by the text scale
    // (textScaler.scale(4 + 0.75 * labelStyle.fontSize), input_decorator.dart:2661-2664),
    // with the label's style bodyLarge (generated/input_decorator_defaults_m3.g.dart:118);
    // none in an outlined field (input_decorator.dart:2690), where the outline's own rule
    // gives 0 as well (input_decorator.dart:1070-1072)
    readonly property real topHeight: !root.hasLabel || root.outlined ? 0 : root.Theme.textScale * (4 + root.finalLabelScale * root.Theme.textTheme.bodyLarge.fontSize)
    // input_decorator.dart:1126-1136
    readonly property real contentHeight: Math.max(root.hasPrefixIcon || root.hasSuffixIcon ? root.iconSlotHeight : 0, root.topHeight + root.contentPaddingTop + root.inputHeight + root.contentPaddingBottom + root.densityOffset)
    // input_decorator.dart:1137-1139
    readonly property real minContainerHeight: root.Theme.minInteractiveDimension
    // input_decorator.dart:1141-1143
    readonly property real implicitContainerHeight: Math.max(root.contentHeight, root.minContainerHeight)
    // input_decorator.dart:1147-1149
    readonly property real interactiveAdjustment: root.minContainerHeight > root.contentHeight ? (root.minContainerHeight - root.contentHeight) / 2 : 0

    // The container as it is: the field without the supporting text below it
    readonly property real containerHeight: Math.max(0, root.height - root.supportingHeight)
    // The top of the input's first line. With an underline it hangs from the top
    // (input_decorator.dart:1164-1170, :1199-1200), in an outlined field it is centered in
    // the container (input_decorator.dart:1188-1189). A field that may be higher than its
    // lines sets another one.
    property real inputTop: root.outlined ? (root.containerHeight - root.inputLineHeight) / 2 : root.contentPaddingTop + root.topHeight + root.interactiveAdjustment + root.densityOffset / 2

    // supportingTextGap (input_decorator.dart:742, :953)
    readonly property real supportingGap: 4
    // The helper or the error text is there, or the error text is still fading away
    // (input_decorator.dart:448-498)
    readonly property bool hasSupporting: root.helperText !== "" || root.hasError || supportingBox.errorProgress > 0
    // input_decorator.dart:959-960
    readonly property real supportingHeight: root.hasSupporting ? root.supportingGap + supportingBox.height : 0

    // The border side of the state. A filled field has the active indicator's
    // (generated/input_decorator_defaults_m3.g.dart:45-66), every other one the outline's,
    // also for its underline (:69-89, input_decorator.dart:2312-2325). Focused comes before
    // hovered here, unlike in other components (:18-26).
    readonly property color borderColorOfState: root.borderColorNow()
    // 2 when focused, else the 1 of BorderSide (flutter: painting/borders.dart)
    readonly property real borderWidthOfState: root.enabled && root.focused ? 2 : 1
    // What is drawn: on the way from one state's border to the next
    // (input_decorator.dart:109-114, :224-229)
    property color borderColor: root.sprung ? root.mixColors(root.borderFrom, root.borderTo, root.borderFade.value) : root.borderColorOfState
    property real borderWidth: root.sprung ? Math.max(0, root.widthSpring.value) : root.borderWidthOfState

    // Material 3 Expressive (see above), not for apps: whether the springs have what moves;
    // whether the durations of Material 3 are off, which they are a moment before and after;
    // the springs, null until they are first needed; and the two colors each color's spring
    // goes between
    property bool sprung: false
    property bool loose: false
    property SpringMotion floatSpring: null
    property SpringMotion widthSpring: null
    property SpringMotion hintSpring: null
    property SpringMotion prefixSpring: null
    property SpringMotion labelFade: null
    property SpringMotion borderFade: null
    property color labelFrom
    property color labelTo
    property color borderFrom
    property color borderTo
    // Whether the field was enabled when its border was last sent on its way; with Material 3
    // when it last became enabled or disabled
    property bool borderEnabled: true

    // The fill (input_decorator.dart:2173-2182) and the hover color that is blended over it
    // (input_decorator.dart:2184-2189): the theme's hover color, black or white at 4 %
    // (theme_data.dart:564), for a filled and enabled field only
    readonly property color interiorColor: root.filled ? root.fillColor : "transparent"
    readonly property color hoverBase: root.Theme.dark ? "white" : "black"
    readonly property color hoverColor: !root.filled || !root.enabled ? "transparent" : root.withOpacity(root.hoverBase, 0.04)
    // 0 to 1 in 15 ms, without a curve (input_decorator.dart:207, :231)
    property real hoverProgress: root.hovering ? 1 : 0
    // What the container is filled with (input_decorator.dart:139): the hover color, its
    // alpha multiplied by the progress (input_decorator.dart:234), over the fill
    readonly property color containerColor: root.alphaBlend(Qt.rgba(root.hoverColor.r, root.hoverColor.g, root.hoverColor.b, root.hoverColor.a * root.hoverProgress), root.interiorColor)

    // How far the label has floated, from 0 to 1; the outline's gap opens with it
    // (input_decorator.dart:2068-2074, :2417)
    property real floatProgress: root.sprung ? root.floatSpring.value : root.labelShouldWithdraw ? 1 : 0
    // _kFinalLabelScale (input_decorator.dart:44)
    readonly property real finalLabelScale: 0.75
    // The gap of the outline at the floated label, from the container's left edge. The
    // floated label is as wide as the label's line times the final scale
    // (input_decorator.dart:1624); the gap has the outline's gap padding of 4 on each side
    // of it (input_border.dart:334) and opens from its start with the label's float
    // (input_border.dart:561-565, input_decorator.dart:2417). No label, no gap.
    readonly property real gapPadding: 4
    readonly property real gapExtent: root.hasLabel ? (labelLine.width * root.finalLabelScale + 2 * root.gapPadding) * Math.max(0, root.floatProgress) : 0
    readonly property real gapStart: root.mirrored ? root.width - labelBox.floatedStart + root.gapPadding - root.gapExtent : labelBox.floatedStart - root.gapPadding

    // The color of the label, at rest and floated
    // (generated/input_decorator_defaults_m3.g.dart:117-138, :141-162)
    readonly property color labelColor: {
        if (!root.enabled)
            return root.withOpacity(root.colors.onSurface, 0.38);
        if (root.hasError)
            return root.focused ? root.colors.error : root.hovering ? root.colors.onErrorContainer : root.colors.error;
        if (root.focused)
            return root.colors.primary;
        return root.colors.onSurfaceVariant;
    }
    // generated/input_decorator_defaults_m3.g.dart:95-100
    readonly property color prefixIconColor: !root.enabled ? root.withOpacity(root.colors.onSurface, 0.38) : root.colors.onSurfaceVariant
    // generated/input_decorator_defaults_m3.g.dart:103-114
    readonly property color suffixIconColor: {
        if (!root.enabled)
            return root.withOpacity(root.colors.onSurface, 0.38);
        if (root.hasError)
            return root.hovering ? root.colors.onErrorContainer : root.colors.error;
        return root.colors.onSurfaceVariant;
    }

    // A new error text appeared on a field that was already there
    signal errorTextShown(string text)

    // The parts, each an item that is exactly the box of what it names, and null while the
    // field has no such part. For measurement and tests.
    readonly property Item labelItem: root.hasLabel ? labelBox : null
    readonly property Item supportingItem: root.hasError ? errorLine : root.helperText !== "" ? helperLine : null
    readonly property Item prefixItem: root.prefixLine
    readonly property Item prefixIconItem: root.hasPrefixIcon ? prefixGlyph : null
    readonly property Item suffixIconItem: root.hasSuffixIcon ? suffixGlyph : null
    // The line of the text before the input and its width, which the input begins behind,
    // also while the text does not show (input_decorator.dart:1022-1028, :1567)
    property Text prefixLine: null
    property real prefixWidth: 0
    // For an input of several lines: the hint's lines and their height
    property alias hintWrapMode: hintLine.wrapMode
    property alias hintMaximumLineCount: hintLine.maximumLineCount
    property alias hintHeight: hintLine.implicitHeight
    readonly property alias hintItem: hintLine
    // The width the hint would like to have
    readonly property real hintImplicitWidth: hintMetrics.advanceWidth

    // Color.withOpacity keeps 8 bits of the opacity (flutter: dart:ui painting.dart:347)
    function withOpacity(color: color, opacity: real): color {
        return Qt.rgba(color.r, color.g, color.b, Math.round(255 * opacity) / 255);
    }

    // Color.alphaBlend (flutter: dart:ui painting.dart:468-500): foreground over
    // background, neither of them premultiplied
    function alphaBlend(foreground: color, background: color): color {
        const alpha = foreground.a;
        if (alpha === 0)
            return background;
        const invAlpha = 1 - alpha;
        if (background.a === 1)
            return Qt.rgba(alpha * foreground.r + invAlpha * background.r, alpha * foreground.g + invAlpha * background.g, alpha * foreground.b + invAlpha * background.b, 1);
        const backAlpha = background.a * invAlpha;
        const outAlpha = alpha + backAlpha;
        return Qt.rgba((foreground.r * alpha + background.r * backAlpha) / outAlpha, (foreground.g * alpha + background.g * backAlpha) / outAlpha, (foreground.b * alpha + background.b * backAlpha) / outAlpha, outAlpha);
    }

    // What assistive technology is told as the field's name, the texts joined by line breaks
    // where they are elements of their own or merged ones in the source:
    // - the text before the input, read before the rest while it shows (the source's
    //   AnimatedOpacity has no semantics while it is transparent; input_decorator.dart:
    //   1785, :1880-1890, :2464-2477)
    // - the label
    // - the hint while the source puts it into the field's semantics: the hint's Text merges
    //   into the field after the label (input_decorator.dart:2747-2756; flutter 3.41.7:
    //   semantics/semantics.dart:6905)
    function semanticName(): string {
        let name = root.prefixText !== "" && root.labelShouldWithdraw ? root.prefixText : "";
        if (root.hasLabel)
            name += (name !== "" ? "\n" : "") + root.labelText;
        if (root.hintInSemantics)
            name += (name !== "" ? "\n" : "") + root.hintText;
        return name;
    }

    function showPrefixText() {
        if (root.prefixText !== "" && root.prefixLine === null) {
            root.prefixLine = prefixComponent.createObject(root) as Text;
        } else if (root.prefixText === "" && root.prefixLine !== null) {
            root.prefixLine.destroy();
            root.prefixLine = null;
            root.prefixWidth = 0;
        }
    }

    // Color.lerp (flutter 3.47.9: engine/src/flutter/lib/ui/painting.dart:424-456), the share
    // kept between 0 and 1
    function mixColors(a: color, b: color, share: real): color {
        const t = Math.max(0, Math.min(1, share));
        return Qt.rgba(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t);
    }

    function spring(role: int): springDescription {
        return Springs.spring(root.Theme.motionScheme, role);
    }

    // borderColorOfState, as a function: what asks while the field's states change gets the
    // color of the states of that moment, whichever of them has been told yet
    function borderColorNow(): color {
        const hovering = root.hovered && root.enabled;
        if (!root.enabled)
            return root.withOpacity(root.colors.onSurface, root.filled ? 0.38 : 0.12);
        if (root.hasError)
            return root.focused ? root.colors.error : hovering ? root.colors.onErrorContainer : root.colors.error;
        if (root.focused)
            return root.colors.primary;
        if (hovering)
            return root.colors.onSurface;
        return root.filled ? root.colors.onSurfaceVariant : root.colors.outline;
    }

    // Whether a spring neither goes to an end nor rests on it
    function goesElsewhere(spring: SpringMotion, end: real): bool {
        return spring.running ? spring.target !== end : spring.value !== end;
    }

    // Compose's InputPhase (TFI:127-132): 0 focused, 1 without the focus and empty, 2 without
    // it and not empty
    function phaseOf(focused: bool, empty: bool): int {
        return focused ? 0 : empty ? 1 : 2;
    }

    // Something that moves may have changed: what the field told (1 the focus, 2 whether it
    // is empty, 3 whether it is enabled, 0 something else). Asks the level of the theme. With Material 3 Expressive
    // the springs have everything, from what is shown, and each goes to its end of now. With
    // Material 3 the durations have it, unless a spring is still on its way: a way that
    // began with springs ends with them, and Material 3 takes the field at rest.
    function changed(told: int) {
        if (!root.completed)
            return;
        if (root.Theme.styleVariant !== Theme.Material3Expressive) {
            if (!root.sprung) {
                // kept for the first change of the other level, which may be this one's
                // becoming enabled
                if (told === 3)
                    root.borderEnabled = root.enabled;
                return;
            }
            let onTheWay = false;
            for (const one of [root.floatSpring, root.widthSpring, root.hintSpring, root.prefixSpring, root.labelFade, root.borderFade])
                onTheWay = onTheWay || one.running;
            if (!onTheWay) {
                // the durations first, so that they take what is shown
                root.loose = false;
                root.sprung = false;
                return;
            }
        }
        const withdrawn = !root.empty || (root.focused && root.enabled);
        // placeholderOpacity (TFI:2066-2070); what hides the hint of a field with a text is
        // its visible, as in Compose (TFI:186-190)
        const hint = root.focused || (root.empty && !root.hasLabel) ? 1 : 0;
        if (!root.sprung) {
            if (root.floatSpring === null) {
                root.floatSpring = SpringParts.motion.createObject(root) as SpringMotion;
                root.widthSpring = SpringParts.motion.createObject(root) as SpringMotion;
                root.hintSpring = SpringParts.motion.createObject(root) as SpringMotion;
                root.prefixSpring = SpringParts.motion.createObject(root) as SpringMotion;
                root.labelFade = SpringParts.motion.createObject(root) as SpringMotion;
                root.borderFade = SpringParts.motion.createObject(root) as SpringMotion;
            }
            root.floatSpring.value = root.floatProgress;
            root.widthSpring.value = root.borderWidth;
            // The hint of a field that had a text was not shown: it has the opacity of the
            // phase before, and one that is still not shown that of its end
            const hintBefore = root.focused ? 1 : 0;
            root.hintSpring.value = !root.empty ? hint : told === 2 ? hintBefore : hintLine.opacity;
            root.prefixSpring.value = root.prefixLine !== null ? root.prefixLine.opacity : withdrawn ? 1 : 0;
            root.labelFrom = labelLine.color;
            root.labelTo = labelLine.color;
            root.labelFade.value = 1;
            root.borderFrom = root.borderColor;
            root.borderTo = root.borderColor;
            root.borderFade.value = 1;
            root.loose = true;
            root.sprung = true;
        }

        // the label and the prefix (TFI:2036-2045, 2074-2088)
        const float = withdrawn ? 1 : 0;
        if (root.goesElsewhere(root.floatSpring, float)) {
            root.floatSpring.spring = root.spring(Springs.FastSpatial);
            root.floatSpring.animateTo(float);
        }
        if (root.goesElsewhere(root.prefixSpring, float)) {
            root.prefixSpring.spring = root.spring(Springs.FastEffects);
            root.prefixSpring.animateTo(float);
        }
        // the hint (TFI:2046-2071): the phase before follows from what the field told
        if (root.goesElsewhere(root.hintSpring, hint)) {
            const now = root.phaseOf(root.focused, root.empty);
            const before = told === 1 ? root.phaseOf(!root.focused, root.empty) : told === 2 ? root.phaseOf(root.focused, !root.empty) : now;
            const slow = (before === 1 && now === 0) || (before === 2 && now === 1);
            root.hintSpring.spring = root.spring(slow ? Springs.SlowEffects : Springs.FastEffects);
            root.hintSpring.animateTo(hint);
        }
        // the label's color (TFI:2090-2112)
        if (root.labelTo !== root.labelColor) {
            root.labelFrom = labelLine.color;
            root.labelTo = root.labelColor;
            root.labelFade.value = 0;
            root.labelFade.spring = root.spring(Springs.FastEffects);
            root.labelFade.animateTo(1);
        }
        // The border (TFI:2123-2141), and the indicator of a filled field (compose material3:
        // TextField.kt:776-800): at once while the field is disabled and when it becomes
        // enabled, where Compose begins a new animation on its end (TFI:2126-2132)
        const atOnce = !root.enabled || !root.borderEnabled;
        root.borderEnabled = root.enabled;
        const border = root.borderColorNow();
        const width = root.enabled && root.focused ? 2 : 1;
        if (root.borderTo !== border) {
            root.borderFrom = root.borderColor;
            root.borderTo = border;
            if (atOnce) {
                root.borderFade.value = 1;
            } else {
                root.borderFade.value = 0;
                root.borderFade.spring = root.spring(Springs.FastEffects);
                root.borderFade.animateTo(1);
            }
        } else if (atOnce) {
            root.borderFade.value = 1;
        }
        if (atOnce) {
            root.widthSpring.value = width;
        } else if (root.goesElsewhere(root.widthSpring, width)) {
            root.widthSpring.spring = root.spring(Springs.FastSpatial);
            root.widthSpring.animateTo(width);
        }
    }

    // The label shakes once when an error text appears on a field whose label has floated
    // (input_decorator.dart:2143-2147)
    function showErrorText() {
        // not hasError: its binding may not have followed the new text yet
        if (root.errorText === "" || !root.completed)
            return;
        supportingBox.shownErrorText = root.errorText;
        if (root.floatProgress === 1)
            shake.restart();
        root.errorTextShown(root.errorText);
    }

    // The container with the supporting text below it (input_decorator.dart:1208-1211). The
    // source has no width of its own (input_decorator.dart:972-981); neither has this item.
    implicitHeight: root.implicitContainerHeight + root.supportingHeight

    onErrorTextChanged: root.showErrorText()
    onFocusedChanged: root.changed(1)
    onEmptyChanged: root.changed(2)
    onEnabledChanged: root.changed(3)
    onHasLabelChanged: root.changed(0)
    onLabelColorChanged: root.changed(0)
    onBorderColorOfStateChanged: root.changed(0)
    onPrefixTextChanged: root.showPrefixText()
    // runs when the whole field has been made, after what its user sets
    Component.onCompleted: {
        root.borderEnabled = root.enabled;
        supportingBox.shownErrorText = root.errorText;
        root.completed = true;
    }

    Behavior on borderColor {
        enabled: !root.loose

        ColorAnimation {
            duration: root.transitionDuration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: root.transitionCurve
        }
    }

    Behavior on borderWidth {
        enabled: !root.loose

        NumberAnimation {
            duration: root.transitionDuration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: root.transitionCurve
        }
    }

    Behavior on hoverProgress {
        NumberAnimation {
            duration: 15
        }
    }

    // Forward along the curve, back along the flipped curve (input_decorator.dart:2070-2074),
    // which is the same curve run from 1 to 0: 1 - curve(t)
    Behavior on floatProgress {
        enabled: !root.loose

        NumberAnimation {
            duration: root.transitionDuration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: root.transitionCurve
        }
    }

    // The label: at rest in the place of the input, in the middle of the container's
    // height; floated it is scaled down about its corner at the start and moved up
    // (input_decorator.dart:1645-1688). This item is the scaled box.
    Item {
        id: labelBox

        // lerpDouble(1.0, _kFinalLabelScale, t) (input_decorator.dart:1664)
        readonly property real labelScale: 1 + (root.finalLabelScale - 1) * root.floatProgress
        // The label begins where the input does, or the text before it
        // (input_decorator.dart:1559-1567). Floated in an outlined field with a prefix icon
        // it moves over the icon, to the content padding (input_decorator.dart:1679-1681).
        readonly property real restStart: root.inputStart - root.prefixWidth
        readonly property real floatedStart: labelBox.restStart + (root.outlined && root.hasPrefixIcon ? root.contentPaddingStart - root.iconSlotWidth : 0)
        // input_decorator.dart:1446-1449
        readonly property real restY: (root.containerHeight - labelLine.height) / 2
        // On the outline, centered on its stroke, which lies inside the edge by half the
        // state's border (input_decorator.dart:1659-1660; the stroke offset is minus the
        // width, flutter: painting/borders.dart); with an underline below the content
        // padding (input_decorator.dart:1663)
        readonly property real floatedY: root.outlined ? -(labelLine.height * root.finalLabelScale) / 2 + root.borderWidthOfState / 2 : root.contentPaddingTop + root.densityOffset / 2
        // input_decorator.dart:1683-1685
        readonly property real start: labelBox.restStart + (labelBox.floatedStart - labelBox.restStart) * root.floatProgress
        // The room of the label (input_decorator.dart:1046-1056), which is larger for the
        // floated label by what it is scaled down (input_decorator.dart:1059-1066). An
        // outlined field gives the room of the suffix icon back while the label floats.
        readonly property real suffixSpace: !root.hasSuffixIcon ? root.contentPaddingEnd : root.outlined ? root.iconSlotWidth + (root.contentPaddingEnd - root.iconSlotWidth) * root.floatProgress : root.iconSlotWidth
        readonly property real maximumWidth: Math.max(0, root.width - (root.inputGap * 2 + (root.hasPrefixIcon ? root.iconSlotWidth : root.contentPaddingStart) + labelBox.suffixSpace)) * (1 + (1 / root.finalLabelScale - 1) * root.floatProgress)
        // From 0 to 1 while the label shakes. The offset is in the label's own lengths,
        // so it is scaled with it (input_decorator.dart:2425-2436).
        property real shakeValue: 0
        readonly property real shakeOffset: 4 * (labelBox.shakeValue <= 0.25 ? -labelBox.shakeValue : labelBox.shakeValue < 0.75 ? labelBox.shakeValue - 0.5 : (1 - labelBox.shakeValue) * 4)

        visible: root.hasLabel
        x: (root.mirrored ? root.width - labelBox.start - labelBox.width : labelBox.start) + labelBox.shakeOffset * labelBox.labelScale
        y: labelBox.restY + (labelBox.floatedY - labelBox.restY) * root.floatProgress
        width: labelLine.width * labelBox.labelScale
        height: labelLine.height * labelBox.labelScale
        baselineOffset: labelLine.baselineOffset * labelBox.labelScale

        Text {
            id: labelLine

            Accessible.ignored: true
            width: Math.min(labelLine.implicitWidth, labelBox.maximumWidth)
            transformOrigin: Item.TopLeft
            scale: labelBox.labelScale
            text: root.labelText
            textFormat: Text.PlainText
            elide: Text.ElideRight // input_decorator.dart:2449
            maximumLineCount: 1
            // TextAlign.start, by the layout and not by the letters. Qt turns the side round
            // itself where the text inherits the mirroring.
            horizontalAlignment: root.mirrored && !labelLine.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
            // bodyLarge with the height 1 (generated/input_decorator_defaults_m3.g.dart:118,
            // input_decorator.dart:2232-2236): a line as high as the font size
            font: root.Theme.textTheme.bodyLarge.font
            lineHeightMode: Text.FixedHeight
            lineHeight: TextLeading.pixelLineHeight(labelLine.font.pixelSize, 1)
            topPadding: TextLeading.topPadding(labelLine.font, labelLine.lineHeight, labelLine.verticalAlignment)
            bottomPadding: TextLeading.bottomPadding(labelLine.font, labelLine.lineHeight, labelLine.verticalAlignment)
            color: root.sprung ? root.mixColors(root.labelFrom, root.labelTo, root.labelFade.value) : root.labelColor

            // AnimatedDefaultTextStyle (input_decorator.dart:2441-2444)
            Behavior on color {
                enabled: !root.loose

                ColorAnimation {
                    duration: root.transitionDuration
                    easing.type: Easing.BezierSpline
                    easing.bezierCurve: root.transitionCurve
                }
            }
        }

        // input_decorator.dart:2076, without a curve
        NumberAnimation {
            id: shake

            target: labelBox
            property: "shakeValue"
            from: 0
            to: 1
            duration: root.transitionDuration
            onFinished: labelBox.shakeValue = 0
        }
    }

    // the hint's own width: its item is as wide as the input and tells none
    TextMetrics {
        id: hintMetrics

        font: root.inputFont
        text: root.hintText
    }

    // The hint, where the input is (input_decorator.dart:1572-1574). It is there while the
    // field is empty and no label stands in its place (input_decorator.dart:2388,
    // :1705-1707), and fades in and out (input_decorator.dart:2389-2395).
    Text {
        id: hintLine

        Accessible.ignored: true
        x: root.mirrored ? root.inputEnd : root.inputStart
        y: root.inputTop
        width: Math.max(0, root.width - root.inputStart - root.inputEnd)
        visible: root.hintText !== "" && root.empty && hintLine.opacity > 0
        // TextAlign.start, by the layout and not by the letters. Qt turns the side round
        // itself where the text inherits the mirroring.
        horizontalAlignment: root.mirrored && !hintLine.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
        opacity: root.sprung ? Math.max(0, Math.min(1, root.hintSpring.value)) : root.empty && !root.hasInlineLabel ? 1 : 0
        text: root.hintText
        textFormat: Text.PlainText
        // one line, as the field has one (text_field.dart:1248-1249,
        // input_decorator.dart:2382-2386); a field of several lines sets more
        elide: Text.ElideRight
        maximumLineCount: 1
        font: root.inputFont
        lineHeightMode: Text.FixedHeight
        lineHeight: root.inputLineHeight
        topPadding: TextLeading.topPadding(hintLine.font, hintLine.lineHeight, hintLine.verticalAlignment)
        bottomPadding: TextLeading.bottomPadding(hintLine.font, hintLine.lineHeight, hintLine.verticalAlignment)
        color: root.hintColor

        Behavior on opacity {
            enabled: !root.loose

            NumberAnimation {
                // _kHintFadeTransitionDuration (input_decorator.dart:65)
                duration: 20
                easing.type: Easing.BezierSpline
                easing.bezierCurve: root.transitionCurve
            }
        }
    }

    // The text before the input: on the input's line, in the hint's style, there while the
    // label does not lie in the place of the input, so with the focus or a text
    // (input_decorator.dart:2468-2477, :1876-1891). It fades in 167 ms along fastOutSlowIn.
    Component {
        id: prefixComponent

        Text {
            id: prefix

            Accessible.ignored: true
            x: root.mirrored ? root.width - root.inputStart : root.inputStart - prefix.width
            y: root.inputTop
            opacity: root.sprung ? Math.max(0, Math.min(1, root.prefixSpring.value)) : root.labelShouldWithdraw ? 1 : 0
            text: root.prefixText
            textFormat: Text.PlainText
            maximumLineCount: 1
            font: root.inputFont
            lineHeightMode: Text.FixedHeight
            lineHeight: root.inputLineHeight
            topPadding: TextLeading.topPadding(prefix.font, prefix.lineHeight, prefix.verticalAlignment)
            bottomPadding: TextLeading.bottomPadding(prefix.font, prefix.lineHeight, prefix.verticalAlignment)
            color: root.hintColor

            onImplicitWidthChanged: root.prefixWidth = prefix.implicitWidth
            Component.onCompleted: root.prefixWidth = prefix.implicitWidth

            Behavior on opacity {
                enabled: !root.loose

                NumberAnimation {
                    duration: root.transitionDuration
                    easing.type: Easing.BezierSpline
                    easing.bezierCurve: root.transitionCurve
                }
            }
        }
    }

    // The slots of the icons: at the two ends of the container, centered in its height
    // (input_decorator.dart:1553-1554, :1576-1577), each icon in the middle of its slot
    // (input_decorator.dart:2512). The arrow is the pointer's shape over a slot
    // (input_decorator.dart:2516, :2556).
    Item {
        id: prefixSlot

        visible: root.hasPrefixIcon
        x: root.mirrored ? root.width - prefixSlot.width : 0
        y: (root.containerHeight - prefixSlot.height) / 2
        width: root.iconSlotWidth
        height: root.iconSlotHeight

        Icon {
            id: prefixGlyph

            anchors.centerIn: parent
            anchors.alignWhenCentered: false
            name: root.prefixIcon
            size: root.iconSize
            color: root.prefixIconColor
        }

        HoverHandler {
            cursorShape: Qt.ArrowCursor
        }
    }

    Item {
        id: suffixSlot

        visible: root.hasSuffixIcon
        x: root.mirrored ? 0 : root.width - suffixSlot.width
        y: (root.containerHeight - suffixSlot.height) / 2
        width: root.iconSlotWidth
        height: root.iconSlotHeight

        Icon {
            id: suffixGlyph

            anchors.centerIn: parent
            anchors.alignWhenCentered: false
            name: root.suffixIcon
            size: root.iconSize
            color: root.suffixIconColor
        }

        HoverHandler {
            cursorShape: Qt.ArrowCursor
        }
    }

    // The helper text, or the error text in its place, below the container. It begins at
    // the content padding and the input gap, also in a field with a prefix icon
    // (input_decorator.dart:997-1002, :1468-1476). The error text fades in and moves down
    // into its place while the helper text fades out, and back
    // (input_decorator.dart:392-498).
    Item {
        id: supportingBox

        // 0: the helper text, 1: the error text. In 167 ms, without a curve
        // (input_decorator.dart:335, :397, :424).
        property real errorProgress: root.hasError ? 1 : 0
        // the error text stays while it fades away
        property string shownErrorText
        readonly property textStyle style: root.Theme.textTheme.bodySmall

        visible: root.hasSupporting
        x: root.contentPaddingStart + root.inputGap
        y: root.containerHeight + root.supportingGap
        width: Math.max(0, root.width - root.contentPaddingStart - root.contentPaddingEnd - 2 * root.inputGap)
        height: supportingBox.style.pixelLineHeight

        Behavior on errorProgress {
            NumberAnimation {
                duration: root.transitionDuration
            }
        }

        Text {
            id: helperLine

            Accessible.ignored: true
            x: root.mirrored ? supportingBox.width - helperLine.width : 0
            width: Math.min(helperLine.implicitWidth, supportingBox.width)
            visible: root.helperText !== "" && helperLine.opacity > 0
            opacity: 1 - supportingBox.errorProgress
            text: root.helperText
            textFormat: Text.PlainText
            elide: Text.ElideRight // input_decorator.dart:404
            maximumLineCount: 1
            horizontalAlignment: root.mirrored && !helperLine.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
            // generated/input_decorator_defaults_m3.g.dart:165-171
            font: supportingBox.style.font
            lineHeightMode: Text.FixedHeight
            lineHeight: supportingBox.style.pixelLineHeight
            topPadding: TextLeading.topPadding(helperLine.font, helperLine.lineHeight, helperLine.verticalAlignment)
            bottomPadding: TextLeading.bottomPadding(helperLine.font, helperLine.lineHeight, helperLine.verticalAlignment)
            color: !root.enabled ? root.withOpacity(root.colors.onSurface, 0.38) : root.colors.onSurfaceVariant
        }

        Text {
            id: errorLine

            Accessible.ignored: true
            x: root.mirrored ? supportingBox.width - errorLine.width : 0
            // from a quarter of its height above (input_decorator.dart:425-429)
            y: -0.25 * errorLine.height * (1 - supportingBox.errorProgress)
            width: Math.min(errorLine.implicitWidth, supportingBox.width)
            visible: errorLine.opacity > 0
            opacity: supportingBox.errorProgress
            text: supportingBox.shownErrorText
            textFormat: Text.PlainText
            elide: Text.ElideRight // input_decorator.dart:436
            maximumLineCount: 1
            horizontalAlignment: root.mirrored && !errorLine.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
            // generated/input_decorator_defaults_m3.g.dart:174-177: the error color in
            // every state
            font: supportingBox.style.font
            lineHeightMode: Text.FixedHeight
            lineHeight: supportingBox.style.pixelLineHeight
            topPadding: TextLeading.topPadding(errorLine.font, errorLine.lineHeight, errorLine.verticalAlignment)
            bottomPadding: TextLeading.bottomPadding(errorLine.font, errorLine.lineHeight, errorLine.verticalAlignment)
            color: root.colors.error
        }
    }
}
