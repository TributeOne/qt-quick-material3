// The counterpart of examples/gallery/pages/SnackBarPage.qml.
//
// SnackBar: the fixed bar with text, with an action and with a close icon, the floating
// bar, and a long action that gets a line of its own. Each bar lies at the bottom edge of
// the framed area, which stands for a screen.
//
// The Qt side's SnackBar is the original's SnackBar with what its ScaffoldMessenger and
// Scaffold do with it; the item it is declared in stands for the Scaffold. Here the framed
// area is a Scaffold of its own under a ScaffoldMessenger of its own, without the
// screen's safe-area paddings, so the bars show in it and not on the page. Showing a bar
// hides the one that is shown and queues the new one, which is how the original closes
// the others first: the new bar comes when the old one has left. actionLabel is a
// SnackBarAction, showCloseIcon the original's own, whose tooltip and name is "Close"
// (snack_bar.dart:720-731), the name the Qt page gives its close icon. persist is the
// original's, which defaults to "has an action" as on the Qt side (snack_bar.dart:323).

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class SnackBarPage extends StatefulWidget {
  const SnackBarPage({super.key});

  @override
  State<SnackBarPage> createState() => _SnackBarPageState();
}

class _SnackBarPageState extends State<SnackBarPage> {
  final GlobalKey<ScaffoldMessengerState> _screen =
      GlobalKey<ScaffoldMessengerState>();
  String _lastEvent = 'nothing yet';

  void _record(String event) => setState(() => _lastEvent = event);

  // The bars, in the order of the buttons
  late final List<(String, SnackBar)> _bars = <(String, SnackBar)>[
    ('Text', const SnackBar(content: Text('Playlist saved'))),
    (
      'Action',
      SnackBar(
        content: const Text('Track removed'),
        action: SnackBarAction(
          label: 'Undo',
          onPressed: () => _record('Undo pressed'),
        ),
      ),
    ),
    (
      'Close icon',
      const SnackBar(content: Text('Library updated'), showCloseIcon: true),
    ),
    (
      'Floating',
      SnackBar(
        behavior: SnackBarBehavior.floating,
        content: const Text('Download finished'),
        action: SnackBarAction(
          label: 'Open',
          onPressed: () => _record('Open pressed'),
        ),
        persist: false,
      ),
    ),
    (
      'Long action',
      SnackBar(
        content: const Text('Connection to the server lost'),
        action: SnackBarAction(
          label: 'Try again now',
          onPressed: () => _record('Try again pressed'),
        ),
        showCloseIcon: true,
      ),
    ),
  ];

  void _show(SnackBar bar) {
    final ScaffoldMessengerState messenger = _screen.currentState!;
    messenger.hideCurrentSnackBar();
    messenger.showSnackBar(bar);
  }

  @override
  Widget build(BuildContext context) {
    final ColorScheme scheme = Theme.of(context).colorScheme;
    return PageColumn(
      children: <Widget>[
        const PageText('Each button shows its bar; the others close first.'),
        Wrap(
          spacing: 8,
          runSpacing: 8,
          children: <Widget>[
            for (final (String label, SnackBar bar) in _bars)
              OutlinedButton(onPressed: () => _show(bar), child: Text(label)),
          ],
        ),
        PageText('Last event: $_lastEvent'),
        // The screen: at most 420 wide, 240 high, a border of 1 in outlineVariant
        ConstrainedBox(
          constraints: const BoxConstraints(maxWidth: 420),
          child: SizedBox(
            height: 240,
            // the bars lie over the border, as the Qt page's lie over its rectangle's
            child: DecoratedBox(
              decoration: BoxDecoration(
                color: scheme.surface,
                border: Border.all(color: scheme.outlineVariant),
              ),
              child: MediaQuery.removePadding(
                context: context,
                removeLeft: true,
                removeTop: true,
                removeRight: true,
                removeBottom: true,
                child: ScaffoldMessenger(
                  key: _screen,
                  child: const Scaffold(
                    backgroundColor: Color(0x00000000),
                    body: SizedBox.expand(),
                  ),
                ),
              ),
            ),
          ),
        ),
      ],
    );
  }
}
