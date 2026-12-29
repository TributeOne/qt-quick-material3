// SPDX-License-Identifier: BSD-3-Clause

import QtQuick

// What a SliverAppBar tells the AppBar it is built on, and nothing an app uses: the values that
// the source's SliverAppBar gives the AppBar inside it (app_bar.dart:1411-1446). An AppBar of
// its own has none.
QtObject {
    // In the place of what scrollTarget says of an AppBar (FlexibleSpaceBarSettings.isScrolledUnder,
    // app_bar.dart:944)
    property bool isScrolledUnder: false
    // The opacity of the title and the icons, from toolbarOpacity (app_bar.dart:1012-1034)
    property real contentOpacity: 1
    // The opacity of the title alone (effectiveTitle, app_bar.dart:1401-1409)
    property real titleOpacity: 1
    // Whether the change of the fill is a spring's with Material 3 Expressive
    property bool springsFill: true
}
