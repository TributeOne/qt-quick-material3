// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtTest
import Material3

// On the software renderer, which the platform plugin offscreen gets, ShaderWarmup makes nothing
// and warns of nothing. The rest is in tst_shaderwarmup.cpp.
Item {
    id: root

    width: 100
    height: 100

    Component {
        id: warmup

        Item {
            ShaderWarmup {}
        }
    }

    TestCase {
        name: "ShaderWarmupSoftware"
        when: windowShown

        function test_nothingOnTheSoftwareRenderer() {
            if (GraphicsInfo.api !== GraphicsInfo.Software)
                skip("is for the software renderer");
            failOnWarning(/.*/);
            const before = root.Window.contentItem.children.length;
            const item = createTemporaryObject(warmup, root);
            verify(item);
            compare(root.Window.contentItem.children.length, before + 1);
            tryCompare(root.Window.contentItem.children, "length", before);
        }
    }
}
