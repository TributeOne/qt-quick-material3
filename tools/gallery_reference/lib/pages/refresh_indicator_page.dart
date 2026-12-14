// The counterpart of examples/gallery/pages/RefreshIndicatorPage.qml.
//
// RefreshIndicator: a list that loads anew when it is pulled down at its start
// and let go, or with the button. Loading takes two seconds and is counted.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class RefreshIndicatorPage extends StatefulWidget {
  const RefreshIndicatorPage({super.key});

  @override
  State<RefreshIndicatorPage> createState() => _RefreshIndicatorPageState();
}

class _RefreshIndicatorPageState extends State<RefreshIndicatorPage> {
  final GlobalKey<RefreshIndicatorState> _indicator =
      GlobalKey<RefreshIndicatorState>();
  int _refreshed = 0;

  Future<void> _load() async {
    await Future<void>.delayed(const Duration(seconds: 2));
    if (mounted) {
      setState(() => ++_refreshed);
    }
  }

  @override
  Widget build(BuildContext context) {
    return RefreshIndicator(
      key: _indicator,
      onRefresh: _load,
      child: ListView.builder(
        itemCount: 41,
        itemBuilder: (BuildContext context, int index) {
          if (index > 0) {
            return ListTile(title: Text('Row $index'));
          }
          return Padding(
            padding: const EdgeInsets.all(16),
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              spacing: 8,
              children: <Widget>[
                const PageText('Pull the list down and let it go.'),
                PageText('Refreshed: $_refreshed'),
                OutlinedButton(
                  onPressed: () => _indicator.currentState!.show(),
                  child: const Text('Refresh'),
                ),
              ],
            ),
          );
        },
      ),
    );
  }
}
