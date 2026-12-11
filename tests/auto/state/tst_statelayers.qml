// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtTest
import Material3

// StateLayers as QML reads it. The values themselves are tested one by one in
// tst_statelayers.cpp.
TestCase {
    function test_values() {
        compare(StateLayers.hoverOpacity, 0.08); // filled_button_defaults_m3.g.dart:50
        compare(StateLayers.focusOpacity, 0.1); // filled_button_defaults_m3.g.dart:53
        compare(StateLayers.pressedOpacity, 0.1); // filled_button_defaults_m3.g.dart:47
        // filled_button_defaults_m3.g.dart:38
        compare(StateLayers.disabledContentOpacity, 0.38);
        // filled_button_defaults_m3.g.dart:29
        compare(StateLayers.disabledContainerOpacity, 0.12);
    }

    name: "StateLayers"
}
