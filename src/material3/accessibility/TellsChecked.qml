// SPDX-License-Identifier: BSD-3-Clause

import QtQuick

// How a button that is selected or not tells assistive technology so, and nothing an app
// uses: the rule of SegmentedButtonSegment, TabButton, NavigationDestination and of the chips
// that can be selected (chip/RawChip.qml),
// which the source gives the role of a button or a tab with the state selected, and of a
// FilledButton, an OutlinedButton or an ElevatedButton of Material 3 Expressive that is checkable
// (buttons/ButtonToggle.qml, which writes what the bindings below bind, since such a button
// is rare).
//
// Only iOS is told by Qt that such an element is selected; macOS, Windows and Android say
// whether it is checked, and that only of one that can be (Qt 6.11.3:
// quiaccessibilityelement.mm:176, qcocoaaccessibility.mm:402-406,
// qwindowsuiamainprovider.cpp:316-319, androidjniaccessibility.cpp:808-809). Both on iOS
// would say it twice. So checkable is false on iOS and true elsewhere, and checked is the
// selection where it is checkable.
//
// The template writes its own over both, the button's checkable and checked, when the
// control is made while assistive technology is on, when that is switched on later
// (QQuickAbstractButton::accessibilityActiveChanged()) and whenever its own change. The
// control binds the two, and gives every change of them back, with whether it is selected
// at that moment:
//
//     Accessible.selected: control.checked
//     Accessible.checkable: tellsChecked.checkable
//     Accessible.checked: tellsChecked.checked
//     Accessible.onCheckableChanged: tellsChecked.keep(control.checked)
//     Accessible.onCheckedChanged: tellsChecked.keep(control.checked)
//
// keep() is given the control's own value and does not take selected, which is bound to it:
// the template writes the new checked before it tells of its own change (Qt 6.11.3:
// qquickabstractbutton.cpp:691-693), so the binding still has the old value then, and the
// old state would be written back and the new one after it, three changes told for one.
//
//     TellsChecked {
//         id: tellsChecked
//
//         control: control
//         selected: control.checked
//     }
QtObject {
    id: root

    // The control whose Accessible is kept
    required property Item control
    // Whether it is selected
    property bool selected: false

    // Whether the platform is told of checked, and not of selected alone. A test sets it.
    property bool checkable: Qt.platform.os !== "ios"
    readonly property bool checked: root.checkable && root.selected

    // Writes what the platform is told over what the template wrote; selected: whether the
    // control is selected now (see above)
    function keep(selected: bool): void {
        const checked = root.checkable && selected;
        if (root.control.Accessible.checkable !== root.checkable)
            root.control.Accessible.checkable = root.checkable;
        if (root.control.Accessible.checked !== checked)
            root.control.Accessible.checked = checked;
    }

    onCheckableChanged: root.keep(root.selected)
    onCheckedChanged: root.keep(root.selected)
}
