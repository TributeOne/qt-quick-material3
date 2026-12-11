// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// Durations and Easings as QML reads them, and a QML animation that runs with them. The
// values themselves are tested one by one in tst_durations.cpp and tst_easings.cpp.
TestCase {
    id: testCase

    component Mover: Item {
        id: mover

        property real position: 0
        property alias animation: positionAnimation

        NumberAnimation {
            id: positionAnimation

            target: mover
            property: "position"
            from: 0
            to: 100
            duration: Durations.short1
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Easings.standard
        }
    }

    function test_durations() {
        compare(Durations.short1, 50); // motion_defaults_m3.g.dart:23
        compare(Durations.medium2, 300); // motion_defaults_m3.g.dart:63
        compare(Durations.extralong4, 1000); // motion_defaults_m3.g.dart:143
    }

    function test_easings() {
        // motion_defaults_m3.g.dart:186, and the end point of the spline
        compare(Easings.standard, [0.2, 0.0, 0.0, 1.0, 1.0, 1.0]);
        // motion_defaults_m3.g.dart:162
        compare(Easings.emphasizedAccelerate, [0.3, 0.0, 0.8, 0.15, 1.0, 1.0]);
        const names = ["emphasizedAccelerate", "emphasizedDecelerate", "linear", "standard", "standardAccelerate", "standardDecelerate", "legacyDecelerate", "legacyAccelerate", "legacy"];
        for (const name of names) {
            compare(Easings[name].length, 6, name);
            compare(Easings[name][4], 1.0, name);
            compare(Easings[name][5], 1.0, name);
        }
    }

    function test_animationTakesACurve() {
        const mover = createTemporaryObject(moverComponent, testCase) as Mover;
        verify(mover);
        compare(mover.animation.duration, 50);
        compare(mover.animation.easing.type, Easing.BezierSpline);
        compare(mover.animation.easing.bezierCurve, [0.2, 0.0, 0.0, 1.0, 1.0, 1.0]);

        mover.animation.start();
        tryCompare(mover.animation, "running", false);
        compare(mover.position, 100);
    }

    name: "Motion"

    Component {
        id: moverComponent

        Mover {}
    }
}
