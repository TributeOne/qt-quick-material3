// SPDX-License-Identifier: BSD-3-Clause

// The bar of navigation_bar/destinations in a window with the insets 34 at the bottom and 20 at
// the left, over the whole scene, 360 x 114. The insets are put on the window's content item,
// where the bar reads them. The window pads its own content with them, so its paddings are set
// to 0 and the scene keeps its size. Parts as in navigation_bar/destinations at rest.

import QtQuick
import QtQuick.Controls
import Material3

NavigationScene {
    id: scene

    function setInsets(host: ApplicationWindow) {
        if (host === null)
            return;
        host.leftPadding = 0;
        host.bottomPadding = 0;
        host.SafeArea.additionalMargins.left = 20;
        host.SafeArea.additionalMargins.bottom = 34;
    }

    Window.onWindowChanged: scene.setInsets(scene.Window.window as ApplicationWindow)
}
