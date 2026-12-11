// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtTest
import Material3

// ElevationOverlay as controls reach it. The values are those of tst_elevationoverlay.cpp,
// where they are worked out.
TestCase {
    // The result keeps the precision of the blend, as in the source, so it is compared as
    // the 8 bits per channel it is drawn with, not with Qt.colorEqual().
    function test_applySurfaceTint() {
        // the surface and the primary color of the baseline light scheme at elevation 1
        const tinted = ElevationOverlay.applySurfaceTint("#fef7ff", "#6750a4", 1);
        compare(tinted.toString(), "#f6eefa");
        const flat = ElevationOverlay.applySurfaceTint("#fef7ff", "#6750a4", 0);
        compare(flat.toString(), "#fef7ff");
    }

    function test_withoutTint() {
        const result = ElevationOverlay.applySurfaceTint("#fef7ff", "transparent", 12);
        verify(Qt.colorEqual(result, "#fef7ff"), "transparent tint: " + result);
    }

    name: "ElevationOverlay"
}
