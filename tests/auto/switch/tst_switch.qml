// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// The style's Switch, the first stage: its size by platform, the track and the thumb off
// and on in the light theme with the numbers of the source (switch.dart,
// generated/switch_defaults_m3.g.dart), and that it toggles and says so.
TestCase {
    id: testCase

    function createStage(platform: int): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        stage.Theme.brightness = Theme.Light;
        return stage;
    }

    // The Tab key goes to the item: pressed where the system lets it reach every control,
    // and given as the key would give it where the system keeps it to text fields and
    // lists (a setting of macOS)
    function tabTo(item: Item) {
        if (Application.styleHints.tabFocusBehavior === Qt.TabFocusAllControls)
            keyClick(Qt.Key_Tab);
        else
            item.forceActiveFocus(Qt.TabFocusReason);
    }

    // The box: switchWidth 52 plus the padding 4 and 4, and the height of the tap target
    // size (switch.dart:582-591): padded 48 on ios, shrinkWrap 40 on macos
    function test_size_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS,
                height: 48
            },
            {
                tag: "android",
                platform: Theme.Android,
                height: 48
            },
            {
                tag: "macos",
                platform: Theme.MacOS,
                height: 40
            },
            {
                tag: "linux",
                platform: Theme.Linux,
                height: 40
            }
        ];
    }

    function test_size(data: var) {
        const stage = createStage(data.platform);
        const control = stage.control;
        compare(control.implicitWidth, 60);
        compare(control.implicitHeight, data.height);
        compare(control.width, 60);
        compare(control.height, data.height);
        const box = control.indicator as SwitchIndicator;
        verify(box);
        compare(box.x, 0);
        compare(box.y, 0);
        compare(box.width, 60);
        compare(box.height, data.height);
        // the track in the middle of the box (switch.dart:1687-1692)
        compare(box.trackItem.x, 4);
        compare(box.trackItem.y, (data.height - 32) / 2);
    }

    function test_offAndOn() {
        const stage = createStage(Theme.MacOS);
        const scheme = stage.Theme.colorScheme;
        const control = stage.control;
        const box = control.indicator as SwitchIndicator;
        const track = box.trackItem as Rectangle;
        const thumb = box.thumbItem as Rectangle;

        // off. The track: generated/switch_defaults_m3.g.dart:213, 210, 80, 93, 134
        verify(!control.checked);
        compare(track.width, 52);
        compare(track.height, 32);
        compare(track.radius, 16);
        compare(track.color, scheme.surfaceContainerHighest);
        compare(track.border.width, 2);
        compare(track.border.color, scheme.outline);
        // the thumb: generated/switch_defaults_m3.g.dart:189, 46; its center half a track
        // height from the left end of the track (switch.dart:1696-1710)
        compare(thumb.width, 16);
        compare(thumb.height, 16);
        compare(thumb.radius, 8);
        compare(thumb.color, scheme.outline);
        compare(thumb.x + thumb.width / 2, 4 + 16);
        compare(thumb.y + thumb.height / 2, 20);

        // on: generated/switch_defaults_m3.g.dart:69, 88, 152, 35
        control.checked = true;
        compare(track.color, scheme.primary);
        compare(track.border.width, 0);
        compare(thumb.width, 24);
        compare(thumb.height, 24);
        compare(thumb.radius, 12);
        compare(thumb.color, scheme.onPrimary);
        compare(thumb.x + thumb.width / 2, 4 + 52 - 16);
        compare(thumb.y + thumb.height / 2, 20);
    }

    // What is drawn: the pixels in the middle of the thumb, of the track beside it and of
    // the outline, on the surface color
    function test_pixels() {
        const stage = createStage(Theme.MacOS);
        const scheme = stage.Theme.colorScheme;
        const control = stage.control;
        const pixel = (x, y) => {
            const image = grabImage(control);
            const ratio = image.width / control.width;
            return image.pixel(Math.floor(x * ratio), Math.floor(y * ratio));
        };
        const same = (a, b) => Math.abs(a.r - b.r) < 0.01 && Math.abs(a.g - b.g) < 0.01 && Math.abs(a.b - b.b) < 0.01;

        verify(same(pixel(20, 20), scheme.outline), "thumb, off");
        verify(same(pixel(40, 20), scheme.surfaceContainerHighest), "track, off");
        verify(same(pixel(30, 5), scheme.outline), "outline, off");
        verify(same(pixel(30, 8), scheme.surfaceContainerHighest), "inside the outline, off");
        verify(same(pixel(30, 2), scheme.surface), "above the track");

        control.checked = true;
        verify(same(pixel(40, 20), scheme.onPrimary), "thumb, on");
        verify(same(pixel(16, 20), scheme.primary), "track, on");
        verify(same(pixel(30, 5), scheme.primary), "no outline, on");
    }

    function test_mirrored() {
        const stage = createStage(Theme.MacOS);
        const control = stage.control;
        stage.LayoutMirroring.enabled = true;
        stage.LayoutMirroring.childrenInherit = true;
        verify(control.mirrored);
        const thumb = (control.indicator as SwitchIndicator).thumbItem;
        // switch.dart:1491-1494: off is at the right, on at the left
        compare(thumb.x + thumb.width / 2, 4 + 52 - 16);
        control.checked = true;
        compare(thumb.x + thumb.width / 2, 4 + 16);
    }

    function test_toggles() {
        const stage = createStage(Theme.MacOS);
        const control = stage.control;
        toggledSpy.target = control;
        toggledSpy.clear();

        mouseClick(control);
        verify(control.checked);
        compare(toggledSpy.count, 1);
        mouseClick(control);
        verify(!control.checked);
        compare(toggledSpy.count, 2);

        verify(control.activeFocusOnTab);
        stage.before.forceActiveFocus();
        testCase.tabTo(control);
        verify(control.activeFocus);
        keyClick(Qt.Key_Space);
        verify(control.checked);
        compare(toggledSpy.count, 3);

        control.enabled = false;
        mouseClick(control);
        verify(control.checked);
        compare(toggledSpy.count, 3);
    }

    function test_accessibility() {
        const stage = createStage(Theme.MacOS);
        const control = stage.control;
        control.text = "Wi-Fi";
        verify(control.Accessible.checkable);
        verify(!control.Accessible.checked);
        control.checked = true;
        verify(control.Accessible.checked);
        compare(control.Accessible.name, "Wi-Fi");
    }

    name: "Switch"
    when: windowShown
    width: 200
    height: 200

    component Stage: FocusScope {
        id: stage

        property alias control: control
        property alias before: before

        width: 100
        height: 60

        Rectangle {
            anchors.fill: parent
            color: stage.Theme.colorScheme.surface
        }

        Item {
            id: before

            activeFocusOnTab: true
        }

        Switch {
            id: control
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }

    SignalSpy {
        id: toggledSpy

        signalName: "toggled"
    }
}
