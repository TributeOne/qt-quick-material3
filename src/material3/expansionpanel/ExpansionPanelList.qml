// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its ExpansionPanelList (expansion_panel.dart) on its
// MergeableMaterial (mergeable_material.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// Panels one below the other that are one piece of material while they are closed, and of which an
// open one parts from its neighbors: the source's ExpansionPanelList (expansion_panel.dart:191),
// an extra type of this style (docs/decisions/0015), with its names. Its children are
// ExpansionPanels, also from a Repeater:
//
//     ExpansionPanelList {
//         width: parent.width
//
//         ExpansionPanel {
//             header: ListTile { title: qsTr("Delivery"); interactive: false }
//             body: ListTile { title: qsTr("Tomorrow") }
//         }
//         ExpansionPanel {
//             header: ListTile { title: qsTr("Payment"); interactive: false }
//             body: ListTile { title: qsTr("By invoice") }
//         }
//     }
//
// Short references in this file: EP expansion_panel.dart, MM mergeable_material.dart, EI
// expand_icon.dart.
//
// The list takes the width it is given, is as high as its panels and does not scroll: it goes into
// a Flickable. Its shadow reaches out of it.
//
// Who has the state. In the source the app has it: a tap calls expansionCallback, and the app
// builds the list anew with another isExpanded. Here there are the two ways of an ExpansionTile.
// By default a tap turns the expanded of the panel, and toggled(panelIndex, expanded) tells it.
// With expandable: false a tap only gives toggled(), with the state that is asked for, and the
// panel turns when the expanded that the app has bound changes:
//
//     ExpansionPanelList {
//         expandable: false
//         onToggled: (index, expanded) => sections.setProperty(index, "open", expanded)
//
//         Repeater {
//             model: sections
//
//             ExpansionPanel {
//                 required property bool open
//
//                 expanded: open
//                 ...
//             }
//         }
//     }
//
// radio is the source's constructor ExpansionPanelList.radio: at most one panel is open. The list
// has the state itself then, by the value of the panels; initialOpenPanelValue names the one that
// is open at first. It is read when the list is made and when radio is switched on. What the app
// gives a panel as expanded has no effect, and expandable neither. When another panel is open,
// toggled() comes twice: first for the panel that closes, which is still open at that moment, and
// then for the one that has opened (EP:354-375). When radio is switched off, the panels keep what
// they show, where the source goes back to the isExpanded of each.
//
// panelIndex counts the panels among the children, also those that are not visible.
//
// forceLayout() places the panels at once. It is needed where a model only moves rows of a
// Repeater, which Qt does not tell (childlayout.h).
//
// Motion. Everything goes along fastOutSlowIn. animationDuration, 200 ms, is that of the header's
// margin, of the body's height and of its opacity, which has only the last 60 % of it for itself
// (EP:438, 473-479). The gaps, the corners beside them, the dividers and the arrow take 200 ms
// whatever it is (MM:188, 579; EI:132). A change on the way turns around where it is: the gaps, the
// arrow and the opacity go back the way they came, in the time that they had taken, the margin, the
// height and the dividers take their whole time again. A body that gets another height while it is
// open moves the panel there in animationDuration. A change that nobody sees is shown at once
// (expansionpanelslayout.h).
//
// What is on its way belongs to the place in the list and not to the panel, as in the source,
// which counts its keys (EP:462): when an open panel is removed, the next one stands in its place
// at once, open, and closes from there.
//
// The looks. A panel has the color scheme's surface, a gap of materialGapSize, 16, on each side
// while it is open, and corners of 2 where nothing joins it (material.dart:74). Between two
// panels that are joined is a line of dividerColor, outlineVariant by default (divider.dart:189-205,
// generated/divider_defaults_m3.g.dart:17): 0.5 at the end of the one and 0.5 at the start of the
// next (MM:554-574), which have their room. elevation, 2, is one of 0, 1, 2, 3, 4, 6, 8, 9, 12, 16
// and 24. The four expandedHeaderPaddings are the source's expandedHeaderPadding: 16 above and
// below (EP:20-22). expandIconColor is black at 54 %, in a dark theme white at 60 % (EI:176-179).
//
// With Theme.Material3Expressive the list is the same: neither the source nor Compose Material 3
// has another form of it. The arrow is an IconButton and has the shapes of that level.
//
// Known deviations from the source: a body narrower than the panel is made as wide as the panel,
// where the source centers it while it is open, and the width follows the list at once, where the
// source moves it as it moves the height. While a body fades out, 200 ms, assistive technology
// still finds it, and one that is higher or wider than 4096 pixels fades piece by piece
// and not as one picture. What happens when radio is switched off is written above. Qt has no hint
// for a tap; the source's is the same text as the arrow's label. A header item that is lower than
// 48 keeps its height, where the source makes it 48 high. The focus of an item in the body goes to
// the arrow when the panel closes, where the source gives it to what had it before. What is in a
// header with canTapOnHeader is told beside the button (ExpansionPanel.qml).
//
// Not ported: dividers and gaps along the horizontal axis (MM:104, which no component uses), the
// size, the padding, expandedColor and disabledColor of the source's ExpandIcon, which a list
// never gives it (EP:413-420), DividerTheme.
ExpansionPanelsLayout {
    id: root

    dividerColor: root.Theme.colorScheme.outlineVariant
    // Colors.black54 and Colors.white60 (colors.dart:335, 437; EI:176-179)
    expandIconColor: root.Theme.dark ? "#99ffffff" : "#8a000000"

    // MM:677-687: always black, whatever the color scheme's shadow is
    shadow: ElevationShadow {
        color: "#000000"
        elevation: root.elevation
        radius: 2 // material.dart:74
        z: -1
    }
}
