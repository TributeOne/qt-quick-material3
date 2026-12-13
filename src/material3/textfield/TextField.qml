// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its TextField (text_field.dart,
// generated/text_field_defaults_m3.g.dart) with the InputDecoration it is given
// (input_decorator.dart). Two rules come from the Flutter framework
// (https://github.com/flutter/flutter) and were read in its version 3.41.7, which is older
// than the one this project is pinned to (cmake/SourcePin.cmake); they are written with
// that version.
// Copyright 2013 The Flutter Authors (material_ui), Copyright 2014 The Flutter Authors (the
// framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A single line of text to edit, with the source's input decoration around it: an
// underline (the default), a fill, or an outline, a label that floats up when the field is
// focused or has text, a helper or an error text below, and an icon at either end.
//
//     TextField {
//         labelText: qsTr("Name")
//         helperText: qsTr("As it is shown to others")
//         border: TextField.Outline
//     }
//
// The decoration's properties have the names of the arguments of the source's
// InputDecoration (input_decorator.dart:2889) and lie on the field itself. A file that
// sets one of them imports Material3: with QtQuick.Controls alone the field works, but the
// tooling does not know the properties.
//
// What Qt's TextField has already keeps its name: placeholderText is the source's
// hintText, a hint that is there while the field is empty and does not float;
// placeholderTextColor is its color; the four paddings are where the text stands, and the
// label follows them; echoMode, maximumLength, readOnly and enabled are the source's
// obscureText, maxLength, readOnly and enabled.
//
// The field takes the width it is given. The source has no width of its own for it
// (input_decorator.dart:972-981) and none is made up here: the implicit width is that of
// the text or the hint with the paddings, as in Qt's Basic style, without a constant.
//
// The source has no ink on a text field: no state layer, no ripple, no focus highlight.
// Hovering shows as the theme's hover color blended over the fill of a filled field
// (input_decorator.dart:139, :2184-2189) and as the border's color (TextFieldDecoration.qml).
// What counts as hovering is a mouse over the field, never a finger that touches it
// (HoverSensor.qml).
//
// For assistive technology the field is one element: the label is its name, followed by
// the hint while the source reads the hint (see Accessible.name below), the error text or
// else the helper text its description, and a new error text is announced. An app's own Accessible.name or
// Accessible.description replaces these.
//
// The line that is edited stays in view: when the field gets the focus and when the user
// types, every Flickable around the field scrolls in 100 ms until the line shows with
// scrollPadding above and below, and it does so at once while the on-screen keyboard comes
// up (CaretReveal, caretreveal.h, with what it does differently from the source). The page
// has one thing to do, to give its Flickable a bottomMargin of what the keyboard covers of
// it, so that its last fields can come up that far.
//
// Parts, for measurement and tests: background is the container, which ends above the
// helper or error text, and the properties that end in Item below, each an item that is
// exactly the box of what it names, or null while the field has no such part.
//
// The highlight of a selection is drawn by the field, not by the template's text: the
// template's would end with the font's own height, where the source's reaches from the top
// of the letters to the bottom of the line. selectionColor is therefore transparent, and
// selectedTextColor is the text's color, which the source does not change either. The
// highlight is one box from the first selected position to the last; in a text that mixes
// writing directions that is more than what is selected.
//
// Differences from the source:
// - Getting the focus by the tab key selects the whole text on the platforms the source
//   does it on, and so does the source for every way to the focus but a tap. Here a focus
//   an app gives (forceActiveFocus) selects nothing.
// - The source reads these platforms from the machine; here they are Theme.platform's,
//   like everything else that differs by platform.
// - The highlight begins where Qt draws the first selected glyph. The original's text
//   engine puts half of the letter spacing before each glyph, Qt all of it after the glyph
//   (engine behaviour, not read): the source's highlight, and its glyphs, stand 0.25 further
//   right for bodyLarge, as every text of this module does against the original.
// - Not ported: the toolbar, the handles and the magnifier of a selection, the counter of
//   maximumLength, more than one line (maxLines).
T.TextField {
    id: control

    // The source's InputDecoration.border, which is an object there: UnderlineInputBorder
    // (input_border.dart:153), the default (input_decorator.dart:2300-2302), or
    // OutlineInputBorder (input_border.dart:331)
    enum Border {
        Underline,
        Outline
    }

    // A label that lies in the place of the text while the field is empty and without
    // focus, and floats above it otherwise
    property string labelText
    // A text below the container
    property string helperText
    // A text below the container in place of the helper text. Not empty: the field shows
    // an error.
    property string errorText
    // Icons at the start and at the end of the container, by their names as Icon takes
    // them
    property string prefixIcon
    property string suffixIcon
    // input_decorator.dart:3014
    property bool filled: false
    property int border: TextField.Underline
    // Used when filled
    property color fillColor: decoration.defaultFillColor
    // text_field.dart:312
    property real cursorWidth: 2
    // The color scheme's primary (app.dart:966-967, text_field.dart:1638). A field with an
    // error has the error color whatever is set here (text_field.dart:1235-1238, :1636).
    property color cursorColor: control.Theme.colorScheme.primary
    // What stays free above and below the line when the field brings it into view
    // (text_field.dart:321), see above. It counts from the next time on.
    property real scrollPadding: 20
    // Whether the field brings its line into view. Not in the source: for an app that wants
    // something else to show first. It is read in the frame that would scroll; false stops a
    // scroll that runs, at once, and true scrolls nothing by itself.
    property bool revealEnabled: true
    // Whether the field gives up the focus when something else in the window is pressed, or
    // nothing (editable_text.dart:6880-6910): with a mouse or a stylus, and on Linux, macOS and
    // Windows with a finger too. The source has onTapOutside to change it. For a button that
    // belongs to the field, one that formats its text say, an app sets this to false. The focus
    // goes to the focus scope around the field.
    property bool releaseFocusOnPressOutside: true

    // The label as it is drawn: the scaled box when it has floated
    readonly property Item labelItem: decoration.labelItem
    // The line of the helper text, or of the error text when there is one
    readonly property Item supportingItem: decoration.supportingItem
    // The squares of the icons
    readonly property Item prefixIconItem: decoration.prefixIconItem
    readonly property Item suffixIconItem: decoration.suffixIconItem
    // The underline, as high as the border is drawn, or the whole outline, which is the
    // container
    readonly property Item indicatorItem: control.border === TextField.Outline ? control.background : underline
    // The line the text is edited in: between the paddings, as high as the style's line
    readonly property Item inputItem: inputBox
    // The highlight of the selection, as far as it lies in the input
    readonly property Item selectionItem: selectionBox.visible ? selectionBox : null

    // No width of its own, see above
    implicitWidth: Math.max(control.contentWidth, decoration.hintImplicitWidth) + control.leftPadding + control.rightPadding
    implicitHeight: decoration.implicitHeight

    // The input begins after the content padding or the prefix icon and ends before the
    // suffix icon (TextFieldDecoration.qml)
    leftPadding: decoration.mirrored ? decoration.endInset : decoration.startInset
    rightPadding: decoration.mirrored ? decoration.startInset : decoration.endInset
    // The template has no line height: the text stands at the top padding, as high as its
    // font. The line of the style is made around it, with the letters in its middle as the
    // source's styles have them (TextLeadingDistribution.even,
    // generated/typography_defaults_m3.g.dart:20).
    topPadding: decoration.inputTop + inputBox.leading
    // The box of the text reaches down to the end of the container, not only to the end of
    // the letters: the template scrolls its text up, and the cursor with it, as soon as the
    // text's line is higher than that box, and its line is rounded up to whole pixels and
    // grows with a glyph from a higher fallback font. The source places the input by its
    // baseline (input_decorator.dart:1163-1170, :1533, :1570), which does not move.
    bottomPadding: decoration.supportingHeight
    // The container ends above the helper or error text
    bottomInset: decoration.supportingHeight

    // generated/text_field_defaults_m3.g.dart:18
    font: control.Theme.textTheme.bodyLarge.font
    // generated/text_field_defaults_m3.g.dart:12-15: the color of bodyLarge, which is
    // onSurface
    color: !control.enabled ? decoration.withOpacity(control.Theme.colorScheme.onSurface, 0.38) : control.Theme.colorScheme.onSurface
    placeholderTextColor: decoration.defaultHintColor
    selectionColor: "transparent"
    selectedTextColor: control.color
    verticalAlignment: TextInput.AlignTop
    // textCapitalization is none by default (text_field.dart:279): the keyboard begins with
    // small letters, where Qt's would begin a sentence with a capital. It corrects and
    // suggests as the source's does (text_field.dart:296, :299).
    inputMethodHints: Qt.ImhNoAutoUppercase

    // The label, and after it the hint while the source puts the hint into the field's
    // semantics: the hint's Text merges into the field after the label, joined by a line
    // break (input_decorator.dart:2747-2756; flutter 3.41.7: semantics/semantics.dart:
    // 6905), while it is shown, in an empty field without a label inside it
    // (input_decorator.dart:2386-2398), and with a label only while the field has the
    // focus (input_decorator.dart:877-883)
    Accessible.name: decoration.hintInSemantics ? (control.labelText !== "" ? control.labelText + "\n" + control.placeholderText : control.placeholderText) : control.labelText
    // The source gives the error text as the field's hint (input_decorator.dart:2756-2758)
    // and the helper text as an element of its own (input_decorator.dart:394-395); here
    // the field has both, one at a time, as it shows them. The hint is no description:
    // the source does not add it there, which would read it twice
    // (input_decorator.dart:2747-2756).
    Accessible.description: control.errorText !== "" ? control.errorText : control.helperText

    // The system's keyboard for passwords (passwordentry.h)
    Component.onCompleted: {
        if (Qt.platform.os === "ios")
            PasswordEntry.watch(control);
    }

    // The whole text is selected when the focus comes by the tab key on macOS, Linux and
    // Windows; on the other platforms the cursor stays where it is, which is the end of a
    // text that was set (flutter 3.41.7:
    // packages/flutter/lib/src/widgets/editable_text.dart:2106-2119, :4776-4794;
    // tools/golden/SCENES.md names the lines of the pinned version).
    onActiveFocusChanged: {
        // only the field with the focus has one
        if (control.activeFocus) {
            inputBox.caretReveal = revealComponent.createObject(control) as CaretReveal;
        } else if (inputBox.caretReveal !== null) {
            inputBox.caretReveal.destroy();
            inputBox.caretReveal = null;
        }
        if (!control.activeFocus || (control.focusReason !== Qt.TabFocusReason && control.focusReason !== Qt.BacktabFocusReason))
            return;
        const platform = control.Theme.platform;
        if (platform === Theme.MacOS || platform === Theme.Linux || platform === Theme.Windows)
            control.selectAll();
    }

    cursorDelegate: TextFieldCursor {
        input: control
        cursorWidth: control.cursorWidth
        color: decoration.hasError ? control.Theme.colorScheme.error : control.cursorColor
        lineHeight: inputBox.height
        leading: inputBox.leading
    }

    // The container: the fill, inside the border's outer shape, which has all four corners
    // rounded by 4 for an outline (input_border.dart:333, :430-432) and the two upper ones
    // for an underline (input_border.dart:155-158, :206-208)
    background: Rectangle {
        topLeftRadius: 4
        topRightRadius: 4
        bottomLeftRadius: decoration.outlined ? 4 : 0
        bottomRightRadius: decoration.outlined ? 4 : 0
        color: decoration.containerColor

        // The underline: a line with square ends along the lower edge, inside the
        // container (input_border.dart:268-273)
        Rectangle {
            id: underline

            visible: !decoration.outlined
            y: parent.height - underline.height
            width: parent.width
            height: decoration.borderWidth
            color: decoration.borderColor
        }

        // The outline, inside the container's edge, open where the floated label is
        // (input_border.dart:540-569): radius is the outer one, as the source's border
        // has it before the stroke is taken off (input_border.dart:552-553)
        Outline {
            anchors.fill: parent
            visible: decoration.outlined
            color: decoration.borderColor
            strokeWidth: decoration.borderWidth
            radius: 4
            gapStart: decoration.gapStart
            gapExtent: decoration.gapExtent
        }
    }

    // The hover that is shown is a mouse's, never a finger's (HoverSensor.qml)
    HoverSensor {
        id: sensor
    }

    Component {
        id: revealComponent

        CaretReveal {
            // The source's caret: as high as the line, on iOS and macOS 2 higher, half of it
            // on either side (TextFieldCursor.qml)
            readonly property real extra: control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.MacOS ? 1 : 0

            input: control
            caretRectangle: Qt.rect(control.cursorRectangle.x, inputBox.y - extra, 1, inputBox.height + 2 * extra)
            scrollPadding: control.scrollPadding
            revealEnabled: control.revealEnabled
        }
    }

    Component {
        id: outsideComponent

        PressOutside {
            field: control
            sparesFingers: control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.Android || control.Theme.platform === Theme.Fuchsia
        }
    }

    FontMetrics {
        id: metrics

        font: control.font
    }

    TextFieldDecoration {
        id: decoration

        anchors.fill: parent
        labelText: control.labelText
        hintText: control.placeholderText
        helperText: control.helperText
        errorText: control.errorText
        prefixIcon: control.prefixIcon
        suffixIcon: control.suffixIcon
        filled: control.filled
        outlined: control.border === TextField.Outline
        fillColor: control.fillColor
        hintColor: control.placeholderTextColor
        focused: control.activeFocus
        hovered: sensor.hovered
        // text that is being composed is text (the source has it in the field's value)
        empty: control.length === 0 && control.preeditText === ""
        mirrored: control.LayoutMirroring.enabled
        inputFont: control.font
        // The line of bodyLarge, 24, and the same multiple for a font size of the app's
        // (generated/typography_defaults_m3.g.dart:135; textleading.h)
        inputLineHeight: TextLeading.pixelLineHeight(control.font.pixelSize, control.Theme.textTheme.bodyLarge.lineHeight)
        inputStart: decoration.mirrored ? control.rightPadding : control.leftPadding
        inputEnd: decoration.mirrored ? control.leftPadding : control.rightPadding

        // The source's error text is a live region (input_decorator.dart:420-422)
        onErrorTextShown: text => control.Accessible.announce(text, Accessible.Polite)
    }

    // Has no part in what is drawn: the box of the input's line
    Item {
        id: inputBox

        // what the line has above the letters: half of what it is higher than the font
        readonly property real leading: (decoration.inputLineHeight - (metrics.ascent + metrics.descent)) / 2
        // what keeps the line in view while the field has the focus, else null
        property CaretReveal caretReveal: null
        // what watches for a press elsewhere, likewise
        property PressOutside pressOutside: null

        readonly property bool watched: control.activeFocus && control.releaseFocusOnPressOutside

        onWatchedChanged: {
            if (inputBox.watched) {
                inputBox.pressOutside = outsideComponent.createObject(control) as PressOutside;
            } else if (inputBox.pressOutside !== null) {
                // at once, it goes only later
                inputBox.pressOutside.field = null;
                inputBox.pressOutside.destroy();
                inputBox.pressOutside = null;
            }
        }

        x: control.leftPadding
        y: decoration.inputTop
        width: Math.max(0, control.width - control.leftPadding - control.rightPadding)
        height: decoration.inputLineHeight
        baselineOffset: control.baselineOffset - inputBox.y
    }

    // The highlight of the selection: the primary color at 40 % (app.dart:964-965), behind
    // the text and above the container, only while the field has the focus
    // (text_field.dart:1750-1751)
    Rectangle {
        id: selectionBox

        // What it depends on beyond the two ends of the selection is named, since the
        // template's positions follow the text and how far it is scrolled silently
        readonly property rect box: selectionBox.boxOf(control.selectionStart, control.selectionEnd, control.displayText, control.contentWidth, control.cursorRectangle)

        // The template counts positions from the text's own left edge, moved by what the
        // text is scrolled.
        function boxOf(selectionStart: int, selectionEnd: int, text: string, contentWidth: real, cursor: rect): rect {
            const start = control.positionToRectangle(selectionStart).x;
            const end = control.positionToRectangle(selectionEnd).x;
            const left = Math.max(inputBox.x, control.leftPadding + Math.min(start, end));
            const right = Math.min(inputBox.x + inputBox.width, control.leftPadding + Math.max(start, end));
            // From the top of the letters to the bottom of the line: what the reference
            // measures for the source's default, BoxHeightStyle.includeLineSpacingMiddle
            // (text_field.dart:1769; flutter 3.41.7:
            // packages/flutter/lib/src/widgets/editable_text.dart:2076-2081), on a single
            // line
            return Qt.rect(left, inputBox.y + inputBox.leading, Math.max(0, right - left), inputBox.height - inputBox.leading);
        }

        z: -0.5
        visible: control.activeFocus && control.selectionStart !== control.selectionEnd
        x: selectionBox.box.x
        y: selectionBox.box.y
        width: selectionBox.box.width
        height: selectionBox.box.height
        color: decoration.withOpacity(control.Theme.colorScheme.primary, 0.4)
    }
}
