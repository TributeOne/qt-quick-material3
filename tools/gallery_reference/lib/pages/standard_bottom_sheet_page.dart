// The counterpart of examples/gallery/pages/StandardBottomSheetPage.qml.
//
// The standard bottom sheet with a DraggableScrollableSheet inside: a sheet that stands at
// the bottom of the page, one row high, and is pulled up to the whole height of the page,
// where it snaps; the two buttons in its first row move it up and down. The page behind it
// stays usable: its button counts its taps.
//
// The sheet is the bottomSheet of a Scaffold of its own, whose body is the page
// (scaffold.dart:1743). Its rows are a ListView on the sheet's ScrollController: with
// nothing to scroll, every drag on it moves the sheet, as on the Qt page. The sheet at rest
// is as high as its first row, a one-line ListTile (list_tile.dart:1499-1506), as a share of
// the page's height. The rows take no taps (no onTap: no press feedback), as on the Qt
// page; the tooltips of the icon buttons are also their names for assistive technology
// (icon_button.dart:905-906).

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class StandardBottomSheetPage extends StatefulWidget {
  const StandardBottomSheetPage({super.key});

  @override
  State<StandardBottomSheetPage> createState() =>
      _StandardBottomSheetPageState();
}

class _StandardBottomSheetPageState extends State<StandardBottomSheetPage> {
  final DraggableScrollableController _controller =
      DraggableScrollableController();
  int _taps = 0;

  @override
  void dispose() {
    _controller.dispose();
    super.dispose();
  }

  void _animateTo(double size) {
    _controller.animateTo(
      size,
      duration: Durations.medium2,
      curve: Easing.standard,
    );
  }

  @override
  Widget build(BuildContext context) {
    // The height of a one-line ListTile (list_tile.dart:1499-1506)
    final double rowHeight =
        56 + Theme.of(context).visualDensity.baseSizeAdjustment.dy;
    return LayoutBuilder(
      builder: (BuildContext context, BoxConstraints constraints) {
        // The sheet at rest is as high as its first row, as a share of the page's height
        final double lowSize = constraints.maxHeight > 0
            ? (rowHeight / constraints.maxHeight).clamp(0.0, 1.0)
            : 0.1;
        return Scaffold(
          body: Padding(
            padding: const EdgeInsets.all(16),
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              spacing: 8,
              children: <Widget>[
                const PageText(
                  'A finger drags the sheet at the bottom, and so do two fingers on a touchpad; a pressed mouse does not. The arrows in the sheet move it too.',
                ),
                TextButton(
                  onPressed: () => setState(() => ++_taps),
                  child: const Text('Tap the page'),
                ),
                PageText('Taps: $_taps'),
              ],
            ),
          ),
          bottomSheet: DraggableScrollableSheet(
            controller: _controller,
            expand: false,
            snap: true,
            initialChildSize: lowSize,
            minChildSize: lowSize,
            builder: (BuildContext context, ScrollController scrollController) {
              return ListView(
                controller: scrollController,
                padding: EdgeInsets.zero,
                children: <Widget>[
                  ListTile(
                    title: const Text('Bottom sheet'),
                    trailing: Row(
                      mainAxisSize: MainAxisSize.min,
                      children: <Widget>[
                        IconButton(
                          tooltip: 'Pull up',
                          icon: const Icon(Icons.keyboard_arrow_up),
                          onPressed: () => _animateTo(1.0),
                        ),
                        IconButton(
                          tooltip: 'Pull down',
                          icon: const Icon(Icons.keyboard_arrow_down),
                          onPressed: () => _animateTo(lowSize),
                        ),
                      ],
                    ),
                  ),
                  for (int i = 1; i <= 5; ++i) ListTile(title: Text('Item $i')),
                ],
              );
            },
          ),
        );
      },
    );
  }
}
