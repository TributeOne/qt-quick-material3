// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtTest
import Material3

// The springs as QML reads them: values with a mass, a stiffness and a damping, and the
// spring of a role under a motion scheme.
TestCase {
    id: testCase

    // follows the scheme of the place it is read at
    readonly property springDescription themed: Springs.spring(Theme.motionScheme, Springs.FastSpatial)

    function test_tokens() {
        // motion_defaults_m3e.g.dart:67-71
        compare(Springs.standardDefaultSpatial.mass, 1);
        compare(Springs.standardDefaultSpatial.stiffness, 700);
        compare(Springs.standardDefaultSpatial.damping, 47.62352359916263);
        // motion_defaults_m3e.g.dart:158-162
        compare(Springs.expressiveFastSpatial.stiffness, 800);
        compare(Springs.expressiveFastSpatial.damping, 33.94112549695428);
        // motion_defaults_m3e.g.dart:210-214
        compare(Springs.expressiveSlowEffects.damping, 56.568542494923804);
    }

    function test_roles() {
        compare(Springs.DefaultSpatial, 0);
        compare(Springs.FastSpatial, 1);
        compare(Springs.SlowSpatial, 2);
        compare(Springs.DefaultEffects, 3);
        compare(Springs.FastEffects, 4);
        compare(Springs.SlowEffects, 5);
    }

    function test_springOfARole() {
        compare(Springs.spring(Theme.StandardMotion, Springs.DefaultSpatial), Springs.standardDefaultSpatial);
        compare(Springs.spring(Theme.ExpressiveMotion, Springs.DefaultSpatial), Springs.expressiveDefaultSpatial);
        compare(Springs.spring(Theme.StandardMotion, Springs.SlowEffects), Springs.standardSlowEffects);
        compare(Springs.spring(Theme.ExpressiveMotion, Springs.FastEffects), Springs.expressiveFastEffects);
        compare(Springs.spring(Theme.StandardMotion, Springs.FastSpatial).stiffness, 1400);
        compare(Springs.spring(Theme.ExpressiveMotion, Springs.SlowSpatial).stiffness, 200);
    }

    // compare() of two springs compares their numbers and not only their type: for two that
    // differ it fails, which the comparisons above rely on
    function test_compareTellsSpringsApart() {
        const fast = Springs.spring(Theme.StandardMotion, Springs.FastSpatial);
        compare(fast.mass, 1);
        compare(fast.stiffness, 1400);
        compare(fast.damping, 67.34983296193096);
        expectFail("", "two springs of other numbers are not the same");
        compare(Springs.standardDefaultSpatial, Springs.expressiveDefaultSpatial);
    }

    function test_roleThatIsNone() {
        ignoreWarning("Material3: Springs.spring(): 99 is no role, DefaultSpatial is taken");
        compare(Springs.spring(Theme.ExpressiveMotion, 99).stiffness, 380);
    }

    function test_springFollowsTheScheme() {
        compare(testCase.Theme.motionScheme, Theme.ExpressiveMotion);
        compare(themed.stiffness, 800);
        testCase.Theme.motionScheme = Theme.StandardMotion;
        compare(themed.stiffness, 1400);
        testCase.Theme.motionScheme = undefined;
        compare(themed.stiffness, 800);
    }

    name: "Springs"
}
