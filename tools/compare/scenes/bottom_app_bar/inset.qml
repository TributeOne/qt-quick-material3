// SPDX-License-Identifier: BSD-3-Clause

// The bar of bottom_app_bar/buttons in a window with the insets 34 at the bottom and 20 at
// the left, over the whole scene, 360 x 114. The insets are put on the window's content
// item, where the bar reads them. The window pads its own content with them, so its
// paddings are set to 0 and the scene keeps its size. Parts as in bottom_app_bar/buttons.

import QtQuick
import QtQuick.Controls
import Material3
import Material3Compare

Scene {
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

    parts: ({
            container: surface(bar.background),
            icon_0: icon(menu.iconItem),
            icon_1: icon(search.iconItem)
        })

    BottomAppBar {
        id: bar

        anchors.bottom: parent.bottom
        width: parent.width

        Row {
            anchors.verticalCenter: parent.verticalCenter

            IconButton {
                id: menu

                icon.name: "menu"
            }

            IconButton {
                id: search

                icon.name: "search"
            }
        }
    }
}
