// The counterpart of examples/gallery/pages/SnackBarMessengerPage.qml.
//
// SnackBarMessenger: messages that wait for each other at the bottom edge of the framed area,
// which stands for a screen, and the ways to end them. Each message is numbered; what became of it
// is written below the buttons.
//
// The original's ScaffoldMessenger does this; the frame is a Scaffold of its own, as on the page
// Snack Bar. It cannot hold the time of a bar: the Qt page's switch for that has no counterpart.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class SnackBarMessengerPage extends StatefulWidget {
  const SnackBarMessengerPage({super.key});

  @override
  State<SnackBarMessengerPage> createState() => _SnackBarMessengerPageState();
}

class _SnackBarMessengerPageState extends State<SnackBarMessengerPage> {
  final GlobalKey<ScaffoldMessengerState> _screen =
      GlobalKey<ScaffoldMessengerState>();
  int _count = 0;
  String _lastClosed = 'none';

  ScaffoldMessengerState get _messenger => _screen.currentState!;

  void _show({bool action = false}) {
    final int handle = ++_count;
    _messenger
        .showSnackBar(
          SnackBar(
            content: Text('Message $handle'),
            behavior: action ? SnackBarBehavior.floating : null,
            action: action
                ? SnackBarAction(label: 'Undo', onPressed: () {})
                : null,
          ),
        )
        .closed
        .then((SnackBarClosedReason reason) {
          if (mounted) {
            setState(() => _lastClosed = '$handle, ${reason.name}');
          }
        });
  }

  @override
  Widget build(BuildContext context) {
    final ColorScheme scheme = Theme.of(context).colorScheme;
    return PageColumn(
      children: <Widget>[
        const PageText('Messages wait until the one before has left.'),
        Wrap(
          spacing: 8,
          runSpacing: 8,
          children: <Widget>[
            for (final (String label, VoidCallback pressed)
                in <(String, VoidCallback)>[
                  ('Message', _show),
                  ('With an action', () => _show(action: true)),
                  (
                    'Hide and show',
                    () {
                      _messenger.hideCurrentSnackBar();
                      _show();
                    },
                  ),
                  ('Hide', () => _messenger.hideCurrentSnackBar()),
                  ('Remove', () => _messenger.removeCurrentSnackBar()),
                  ('Clear', () => _messenger.clearSnackBars()),
                ])
              OutlinedButton(onPressed: pressed, child: Text(label)),
          ],
        ),
        PageText('Last closed: $_lastClosed'),
        ConstrainedBox(
          constraints: const BoxConstraints(maxWidth: 420),
          child: SizedBox(
            height: 240,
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
