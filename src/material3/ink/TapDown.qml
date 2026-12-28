// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): when its InkResponse (ink_well.dart) begins its ink,
// and from the Flutter framework (https://github.com/flutter/flutter, 3.47.9): when a tap is
// told of (gestures/tap.dart, gestures/arena.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// The press of a control as its ink shows it, the source's tap down. Not for apps.
//
// The InkResponse's GestureDetector calls handleTapDown on it (ink_well.dart:1471), which starts
// the splash (ink_well.dart:1212-1214, 1249-1271). Where another recognizer wants the finger too
// (fingerWaits), its tap down is late: the arena is not decided at the press, and the tap
// recognizer tells of the tap down at its deadline (flutter 3.47.9: gestures/tap.dart:212,
// didExceedDeadline and _checkDown at 343-345 and 370-376), kPressTimeout, 100 ms
// (gestures/constants.dart:14). A finger lifted before the deadline sweeps the arena
// (gestures/binding.dart:542), whose first member, the tap, wins (gestures/arena.dart:157-177)
// and tells of the tap down and the tap together (gestures/tap.dart:348-354, 370-385). A mouse
// has the tap down at once; the keys and the press of assistive technology press the control in
// its middle, where the template puts their press, and start the splash at once
// (ink_well.dart:921-926).
//
// down is for the layer's pressed; confirmed() and canceled() are for its confirm() and
// cancel(). The control gives its Keys.onPressed to notePress().
QtObject {
    id: root

    required property T.AbstractButton control
    // Whether a finger's tap has a rival in the source's gesture arena
    property bool fingerWaits: true
    // Whether the ink shows the press
    readonly property bool down: inner.down

    // The press ended, and then, only after a release, it was a tap
    signal canceled
    signal confirmed

    // Space presses the control, not a pointer. The key is left to the template.
    function notePress(event: KeyEvent): void {
        if (event.key === Qt.Key_Space && !event.isAutoRepeat)
            inner.key = true;
        event.accepted = false;
    }

    readonly property QtObject state: QtObject {
        id: inner

        property bool down: false
        // A finger was lifted before the deadline: the tap down comes with the release
        property bool pending: false
        // Space pressed the control, not a pointer
        property bool key: false
        // Bound, and not asked for at the press: the singleton hears of a finger only once it is
        // there, and this makes it before the first press
        readonly property bool finger: PointerWatch.finger
    }

    readonly property SequentialAnimation deadline: SequentialAnimation {
        id: pressTimeout

        PauseAnimation {
            duration: 100 // kPressTimeout (flutter 3.47.9: gestures/constants.dart:14)
        }

        ScriptAction {
            script: inner.down = true
        }
    }

    readonly property Connections presses: Connections {
        function onDownChanged() {
            if (root.control.down) {
                if (root.fingerWaits && inner.finger && !inner.key)
                    pressTimeout.restart();
                else
                    inner.down = true;
                return;
            }
            inner.pending = pressTimeout.running;
            pressTimeout.stop();
            inner.key = false;
            inner.down = false;
            root.canceled();
        }

        function onReleased() {
            if (inner.pending) {
                inner.pending = false;
                inner.down = true;
                inner.down = false;
            }
            root.confirmed();
        }

        function onCanceled() {
            inner.pending = false;
        }

        target: root.control
    }
}
