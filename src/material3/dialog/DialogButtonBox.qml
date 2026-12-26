// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the actions of its AlertDialog (dialog.dart:898-918)
// with the Material 3 defaults (generated/dialog_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// The buttons of a dialog: the source's actions of an AlertDialog. The footer of the
// style's Dialog is one; its buttons are its children, or standardButtons:
//
//     footer: DialogButtonBox {
//         TextButton { text: qsTr("Cancel"); onClicked: dialog.reject() }
//         TextButton { text: qsTr("Delete"); onClicked: dialog.accept() }
//     }
//
// - 24 to the left, to the right and below the buttons (dialog_defaults_m3.g.dart:45-46).
//   Above them nothing, and 24 in a dialog that has neither an icon nor a title nor
//   content, where the buttons are the first part (dialog.dart:900-906). The paddings are
//   the control's and can be set; one that an app sets stays, as the source's
//   actionsPadding takes the place of the default with its 24 above (dialog.dart:908).
// - The buttons stand in a row at the end edge, 8 apart (dialog.dart:899, 910-911), each
//   in its own size; a lower one in the middle of the highest. When they do not fit side
//   by side, all of them stand below each other, the first on top, each at the end edge
//   (dialog.dart:912-914). See DialogButtonBoxLayout.
// - A standard button is a TextButton.
// - No background: the dialog's surface shows.
// - Without a button that is shown (none, or all hidden by the app) it takes no room.
//
// The order is the same on every platform. Buttons without a role stay in the order they
// are written in, as the source's actions do (dialog.dart:915). Buttons with a role, which
// the standard buttons are, are sorted by the box of Qt Quick Controls, by the one policy
// set here: actions first, then what rejects, what destroys, what accepts, and buttons
// without a role last. That puts Cancel before OK, as dialogs of the source are written.
//
// A button with a role emits accepted(), rejected() and the other signals of the box, and
// in a dialog's footer closes the dialog accordingly, as with every style of Qt. A button
// without a role does nothing by itself.
//
// No button has the focus before the keyboard or a click gives it, and the box itself
// takes none: the source's dialog keeps the focus on its route (flutter 3.47.9:
// widgets/routes.dart:1136-1138), where Qt gives the first button with the accept role the
// focus and a Dialog that opens with nothing focused gives it to its box. The box gives
// such a focus up to the dialog, and its buttons keep theirs within the scope of
// DialogButtonBoxLayout.
//
// While the style's Dialog closes, it sets closing, and the buttons, standard ones and
// an app's own, take no pointer: they are not found under it (Item.containmentMask), and
// what the pointer does reaches what lies below the dialog. The source's route ignores
// pointers on its content while it runs backwards (flutter: widgets/routes.dart:
// 1223-1225, read at 3.41.7), so a second click on the button that closed the dialog
// presses it no second time. A mask an app has set on a button comes back afterwards.
//
// Known deviations from the source: alignment is not the source's actionsAlignment: it
// is set so that the box leaves the buttons their sizes, and the buttons are at the end
// edge whatever it says. Not ported: actionsAlignment, actionsOverflowAlignment,
// actionsOverflowDirection, actionsOverflowButtonSpacing, buttonPadding.
T.DialogButtonBox {
    id: control

    // Set by the style's Dialog while it closes (see above)
    property bool closing: false
    // Set by the style's Dialog while it has nothing above the buttons, neither an icon nor
    // a title nor content: the source's isFirst (dialog.dart:900)
    property bool first: false

    // Without a button that is shown the box takes no room, its paddings neither: the
    // source has no actions then (dialog.dart:898)
    implicitWidth: layout.buttonCount > 0 ? layout.rowWidth + control.leftPadding + control.rightPadding : 0
    implicitHeight: control.implicitHeightAt(control.width)
    // The buttons are placed in all the room inside the paddings. The box of Qt Quick
    // Controls would make the content as wide as its buttons and move that.
    contentWidth: control.availableWidth
    contentHeight: layout.implicitHeight

    // (buttonPadding?.horizontal ?? 16) / 2 (dialog.dart:899)
    spacing: 8
    // actionsPadding (dialog_defaults_m3.g.dart:45-46), to which Material 3 adds 24 above
    // where nothing is above the buttons, and else nothing (dialog.dart:900-906)
    leftPadding: 24
    rightPadding: 24
    topPadding: control.first ? 24 : 0
    bottomPadding: 24
    // Without an alignment the box of Qt Quick Controls makes all buttons equally wide and
    // fills its width with them
    alignment: Qt.AlignRight
    // One order on every platform; the default is the platform's
    buttonLayout: T.DialogButtonBox.AndroidLayout

    delegate: TextButton {}

    // Qt's Dialog gives its box the focus when it opens with nothing focused
    // (QQuickDialog::itemChange() in qquickdialog.cpp of qtdeclarative 6.11.3); the box
    // takes no keys and gives it back to the dialog's scope
    onActiveFocusChanged: {
        if (control.activeFocus && !layout.activeFocus)
            control.focus = false;
    }

    NoPointer {
        id: noPointer
    }

    // One mask per button while the dialog closes: a mask on the box would not keep the
    // pointer from its buttons, which Qt finds under the pointer by their own masks
    Instantiator {
        model: control.contentChildren

        delegate: Binding {
            required property Item modelData

            target: modelData
            property: "containmentMask"
            value: noPointer
            when: control.closing
            restoreMode: Binding.RestoreBindingOrValue
        }
    }

    // The height the box asks for when it is as wide as width: the row's, or the column's
    // when the row does not fit inside the paddings (flutter: widgets/overflow_bar.dart:522,
    // 539, 545). It does not need the box to have that width: the style's Dialog asks it
    // with its own width, which it has before Qt gives it to its footer. A height that
    // waited for the footer's width would come back into the dialog's implicitHeight
    // while the dialog lays itself out for it, a binding loop.
    function implicitHeightAt(width: real): real {
        if (layout.buttonCount === 0)
            return 0;
        const row = width - control.leftPadding - control.rightPadding;
        return (layout.rowWidth > row ? layout.columnHeight : layout.rowHeight) + control.topPadding + control.bottomPadding;
    }

    contentItem: DialogButtonBoxLayout {
        id: layout

        box: control
        spacing: control.spacing
        mirrored: control.mirrored
    }
}
