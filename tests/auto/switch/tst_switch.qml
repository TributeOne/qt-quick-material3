// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3
import "../pixels.js" as Pixels

// The style's Switch: its size by platform, the track, its outline and the thumb off and
// on, enabled and disabled, in both themes, with the numbers of the source (switch.dart,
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

    // Color.withOpacity, which keeps 8 bits of the opacity (flutter 3.47.9:
    // engine/src/flutter/lib/ui/painting.dart:345-348)
    function withOpacity(color: color, opacity: real): color {
        return Qt.rgba(color.r, color.g, color.b, Math.round(255 * opacity) / 255);
    }

    // a over b, b opaque: Color.alphaBlend (flutter 3.47.9:
    // engine/src/flutter/lib/ui/painting.dart:468-484), and what is drawn on b
    function over(a: color, b: color): color {
        return Qt.rgba(a.r * a.a + b.r * (1 - a.a), a.g * a.a + b.g * (1 - a.a), a.b * a.a + b.b * (1 - a.a), 1);
    }

    function same(a: color, b: color): bool {
        return Math.abs(a.r - b.r) < 0.01 && Math.abs(a.g - b.g) < 0.01 && Math.abs(a.b - b.b) < 0.01 && Math.abs(a.a - b.a) < 0.01;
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
        const outline = box.outlineItem as Rectangle;
        const thumb = box.thumbItem as Rectangle;

        // off. The track: generated/switch_defaults_m3.g.dart:213, 210, 80; the outline, a
        // stroke of 2 over the track's outer two pixels: :93, 134 (switch.dart:1731-1748)
        verify(!control.checked);
        compare(track.width, 52);
        compare(track.height, 32);
        compare(track.radius, 16);
        compare(track.color, scheme.surfaceContainerHighest);
        verify(outline.visible);
        compare(outline.parent, track);
        compare(outline.x, 0);
        compare(outline.y, 0);
        compare(outline.width, 52);
        compare(outline.height, 32);
        compare(outline.radius, 16);
        compare(outline.color.a, 0);
        compare(outline.border.width, 2);
        compare(outline.border.color, scheme.outline);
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
        verify(!outline.visible);
        compare(thumb.width, 24);
        compare(thumb.height, 24);
        compare(thumb.radius, 12);
        compare(thumb.color, scheme.onPrimary);
        compare(thumb.x + thumb.width / 2, 4 + 52 - 16);
        compare(thumb.y + thumb.height / 2, 20);
    }

    // The thumb has arrived at the side of the value
    function settled(control: Switch): bool {
        return !(control.indicator as SwitchIndicator).motion.animating;
    }

    // What is drawn: the pixels in the middle of the thumb, of the track beside it and of
    // the outline, on the surface color
    // The pixel of the control at (x, y) in its coordinates
    function pixelAt(control: Item, x: real, y: real): color {
        const image = grabImage(control);
        return Pixels.at(image, control, x, y);
    }

    function test_pixels() {
        const stage = createStage(Theme.MacOS);
        const scheme = stage.Theme.colorScheme;
        const control = stage.control;

        verify(sameRgb(pixelAt(control, 20, 20), scheme.outline), "thumb, off");
        verify(sameRgb(pixelAt(control, 40, 20), scheme.surfaceContainerHighest), "track, off");
        verify(sameRgb(pixelAt(control, 30, 5), scheme.outline), "outline, off");
        verify(sameRgb(pixelAt(control, 30, 8), scheme.surfaceContainerHighest), "inside the outline, off");
        verify(sameRgb(pixelAt(control, 30, 2), scheme.surface), "above the track");

        control.checked = true;
        tryVerify(() => testCase.settled(control));
        verify(sameRgb(pixelAt(control, 40, 20), scheme.onPrimary), "thumb, on");
        verify(sameRgb(pixelAt(control, 16, 20), scheme.primary), "track, on");
        verify(sameRgb(pixelAt(control, 30, 5), scheme.primary), "no outline, on");
    }

    // Disabled, off and on: generated/switch_defaults_m3.g.dart:19-24 (thumb), 53-58
    // (track), 87-92 (outline). The thumb is blended over the color scheme's surface, so
    // that the track does not show through it (switch.dart:1645-1648). Nothing else
    // changes: no opacity (switch.dart:901, 1060-1061), the same sizes and places.
    function test_disabled_data(): var {
        return [
            {
                tag: "light",
                brightness: Theme.Light
            },
            {
                tag: "dark",
                brightness: Theme.Dark
            }
        ];
    }

    function test_disabled(data: var) {
        const stage = createStage(Theme.MacOS);
        stage.Theme.brightness = data.brightness;
        const scheme = stage.Theme.colorScheme;
        const control = stage.control;
        const box = control.indicator as SwitchIndicator;
        const track = box.trackItem as Rectangle;
        const outline = box.outlineItem as Rectangle;
        const thumb = box.thumbItem as Rectangle;

        control.enabled = false;
        verify(!box.enabled);
        compare(box.opacity, 1);
        compare(control.opacity, 1);
        // off: surfaceContainerHighest at 0.12, the outline onSurface at 0.12, the thumb
        // onSurface at 0.38 over the surface
        verify(same(track.color, withOpacity(scheme.surfaceContainerHighest, 0.12)), "track, off");
        compare(track.color.a, 31 / 255);
        verify(outline.visible);
        compare(outline.border.width, 2);
        verify(same(outline.border.color, withOpacity(scheme.onSurface, 0.12)), "outline, off");
        verify(same(thumb.color, over(withOpacity(scheme.onSurface, 0.38), scheme.surface)), "thumb, off");
        compare(thumb.color.a, 1);
        compare(thumb.width, 16);
        compare(thumb.x + thumb.width / 2, 4 + 16);

        // on: the track onSurface at 0.12, no outline, the thumb the surface
        control.checked = true;
        verify(same(track.color, withOpacity(scheme.onSurface, 0.12)), "track, on");
        verify(!outline.visible);
        compare(thumb.color, scheme.surface);
        compare(thumb.width, 24);
        compare(thumb.x + thumb.width / 2, 4 + 52 - 16);

        // and back
        control.enabled = true;
        compare(track.color, scheme.primary);
        compare(thumb.color, scheme.onPrimary);
        control.checked = false;
        compare(track.color, scheme.surfaceContainerHighest);
        compare(outline.border.color, scheme.outline);
        compare(thumb.color, scheme.outline);
    }

    // What a disabled switch draws on the surface: the track at its opacity over the
    // surface, the outline over the track, the opaque thumb
    function test_disabledPixels_data(): var {
        return test_disabled_data();
    }

    function test_disabledPixels(data: var) {
        const stage = createStage(Theme.MacOS);
        stage.Theme.brightness = data.brightness;
        const scheme = stage.Theme.colorScheme;
        const control = stage.control;
        const surface = scheme.surface;
        control.enabled = false;
        const offTrack = over(withOpacity(scheme.surfaceContainerHighest, 0.12), surface);
        verify(sameRgb(pixelAt(control, 20, 20), over(withOpacity(scheme.onSurface, 0.38), surface)), "thumb, off");
        verify(sameRgb(pixelAt(control, 40, 20), offTrack), "track, off");
        verify(sameRgb(pixelAt(control, 30, 5), over(withOpacity(scheme.onSurface, 0.12), offTrack)), "outline over the track, off");
        verify(sameRgb(pixelAt(control, 30, 2), surface), "above the track");

        control.checked = true;
        tryVerify(() => testCase.settled(control));
        const onTrack = over(withOpacity(scheme.onSurface, 0.12), surface);
        verify(sameRgb(pixelAt(control, 40, 20), surface), "thumb, on");
        verify(sameRgb(pixelAt(control, 16, 20), onTrack), "track, on");
        verify(sameRgb(pixelAt(control, 30, 5), onTrack), "no outline, on");
    }

    function sameRgb(a: color, b: color): bool {
        return Math.abs(a.r - b.r) < 0.01 && Math.abs(a.g - b.g) < 0.01 && Math.abs(a.b - b.b) < 0.01;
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

    // Return and Enter toggle the switch as Space does: the source's ActivateIntent
    // (flutter 3.47.9: widgets/app.dart:1265-1267, 1346-1348); a disabled switch takes no
    // key
    function test_returnAndEnterToggle() {
        const stage = createStage(Theme.MacOS);
        const control = stage.control;
        toggledSpy.target = control;
        toggledSpy.clear();
        stage.before.forceActiveFocus();
        testCase.tabTo(control);
        verify(control.activeFocus);
        keyClick(Qt.Key_Return);
        verify(control.checked);
        compare(toggledSpy.count, 1);
        keyClick(Qt.Key_Enter);
        verify(!control.checked);
        compare(toggledSpy.count, 2);
        control.enabled = false;
        keyClick(Qt.Key_Return);
        keyClick(Qt.Key_Enter);
        verify(!control.checked);
        compare(toggledSpy.count, 2);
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
