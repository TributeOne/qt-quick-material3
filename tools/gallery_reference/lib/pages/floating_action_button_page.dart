// The counterpart of examples/gallery/pages/FloatingActionButtonPage.qml.
//
// FloatingActionButton.extended over a list, at the default place of the Scaffold: 16 from
// the edges, above the window's lower inset. A tap on it opens a fixed SnackBar, which moves
// it up. In the list's header the button with a label alone, disabled, which looks the
// same, and the regular, the small and the large button side by side.
//
// The page has a Scaffold of its own for the button, and a ScaffoldMessenger, so that the
// bar is shown by that Scaffold and not by the one of the gallery around it. The buttons
// have no hero tag: there are several of them in one route.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class FloatingActionButtonPage extends StatefulWidget {
  const FloatingActionButtonPage({super.key});

  @override
  State<FloatingActionButtonPage> createState() =>
      _FloatingActionButtonPageState();
}

class _FloatingActionButtonPageState extends State<FloatingActionButtonPage> {
  final GlobalKey<ScaffoldMessengerState> _messenger =
      GlobalKey<ScaffoldMessengerState>();
  int _taps = 0;
  bool _barShown = false;

  void _tap() => setState(() => ++_taps);

  void _create() {
    _tap();
    if (_barShown) {
      return;
    }
    _barShown = true;
    _messenger.currentState!
        .showSnackBar(const SnackBar(content: Text('Created')))
        .closed
        .then((_) => _barShown = false);
  }

  @override
  Widget build(BuildContext context) {
    final double inset = MediaQuery.paddingOf(context).bottom;
    return ScaffoldMessenger(
      key: _messenger,
      child: Scaffold(
        body: ListView(
          // the last row can be scrolled out from under the button
          padding: EdgeInsets.only(bottom: 88 + inset),
          children: <Widget>[
            _header(),
            for (int row = 1; row <= 30; ++row)
              ListTile(title: Text('Row $row')),
          ],
        ),
        floatingActionButton: FloatingActionButton.extended(
          heroTag: null,
          onPressed: _create,
          icon: const Icon(Icons.add),
          label: const Text('Create'),
        ),
      ),
    );
  }

  Widget _header() {
    return Padding(
      padding: const EdgeInsets.symmetric(horizontal: 16),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        spacing: 8,
        children: <Widget>[
          const SectionTitle('A label alone', titleSmall: true, topMargin: 16),
          FloatingActionButton.extended(
            heroTag: null,
            onPressed: _tap,
            label: const Text('Label'),
          ),
          const SectionTitle('Disabled', titleSmall: true, topMargin: 16),
          const FloatingActionButton.extended(
            heroTag: null,
            onPressed: null,
            icon: Icon(Icons.add),
            label: Text('Label'),
          ),
          const SectionTitle(
            'Regular, small and large',
            titleSmall: true,
            topMargin: 16,
          ),
          Row(
            spacing: 16,
            children: <Widget>[
              FloatingActionButton(
                heroTag: null,
                onPressed: _tap,
                child: const Icon(Icons.add),
              ),
              FloatingActionButton.small(
                heroTag: null,
                onPressed: _tap,
                child: const Icon(Icons.add),
              ),
              FloatingActionButton.large(
                heroTag: null,
                onPressed: _tap,
                child: const Icon(Icons.add),
              ),
            ],
          ),
          const SectionTitle('Over a list', titleSmall: true, topMargin: 16),
          PageText('Taps: $_taps'),
        ],
      ),
    );
  }
}
