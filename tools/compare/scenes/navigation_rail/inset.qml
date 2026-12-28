// SPDX-License-Identifier: BSD-3-Clause

// The rail of navigation_rail/icons in a window with the insets 20 at the left, 24 at the top,
// 10 at the right and 34 at the bottom, as navigation_bar/inset has them.

import QtQuick
import QtQuick.Controls
import Material3

RailScene {
    id: scene

    function setInsets(host: ApplicationWindow) {
        if (host === null)
            return;
        host.leftPadding = 0;
        host.topPadding = 0;
        host.rightPadding = 0;
        host.bottomPadding = 0;
        host.SafeArea.additionalMargins.left = 20;
        host.SafeArea.additionalMargins.top = 24;
        host.SafeArea.additionalMargins.right = 10;
        host.SafeArea.additionalMargins.bottom = 34;
    }

    labelParts: false
    Window.onWindowChanged: scene.setInsets(scene.Window.window as ApplicationWindow)
}
