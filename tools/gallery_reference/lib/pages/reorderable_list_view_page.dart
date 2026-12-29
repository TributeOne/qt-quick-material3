// The counterpart of examples/gallery/pages/ReorderableListViewPage.qml.
//
// ReorderableListView: rows of different heights with what the platform has, a handle or a long
// press; and a horizontal one whose cards have handles of their own and grow while they are
// dragged.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class ReorderableListViewPage extends StatefulWidget {
  const ReorderableListViewPage({super.key});

  @override
  State<ReorderableListViewPage> createState() =>
      _ReorderableListViewPageState();
}

class _ReorderableListViewPageState extends State<ReorderableListViewPage> {
  final List<int> _rows = List<int>.generate(30, (int index) => index + 1);
  final List<String> _cards = <String>['A', 'B', 'C', 'D', 'E', 'F'];

  void _move<T>(List<T> items, int oldIndex, int newIndex) =>
      setState(() => items.insert(newIndex, items.removeAt(oldIndex)));

  Widget _card(BuildContext context, int index) {
    final ColorScheme scheme = Theme.of(context).colorScheme;
    return SizedBox(
      key: ValueKey<String>(_cards[index]),
      width: 112,
      child: Stack(
        children: <Widget>[
          Positioned.fill(
            left: 4,
            top: 4,
            right: 4,
            bottom: 4,
            child: DecoratedBox(
              decoration: BoxDecoration(
                color: scheme.secondaryContainer,
                borderRadius: BorderRadius.circular(12),
              ),
            ),
          ),
          Positioned(
            left: 20,
            top: 0,
            bottom: 0,
            child: Center(
              child: Text(
                _cards[index],
                style: Theme.of(context).textTheme.bodyMedium
                    ?.copyWith(color: scheme.onSecondaryContainer),
              ),
            ),
          ),
          Positioned(
            left: 64,
            top: 0,
            bottom: 0,
            width: 48,
            child: ReorderableDragStartListener(
              index: index,
              child: ColoredBox(
                color: Colors.transparent,
                child: Icon(
                  Icons.drag_indicator,
                  color: scheme.onSecondaryContainer,
                ),
              ),
            ),
          ),
        ],
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    return Padding(
      padding: const EdgeInsets.symmetric(vertical: 16),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        spacing: 8,
        children: <Widget>[
          const SectionTitle(
            'Rows',
            topMargin: 0,
            sideMargin: 16,
            titleSmall: true,
          ),
          Expanded(
            child: ReorderableListView.builder(
              itemCount: _rows.length,
              itemBuilder: (BuildContext context, int index) => ListTile(
                key: ValueKey<int>(_rows[index]),
                title: Text('Item ${_rows[index]}'),
                subtitle: _rows[index] % 3 == 0
                    ? const Text('With a second line')
                    : null,
                onTap: () {},
              ),
              onReorderItem: (int oldIndex, int newIndex) =>
                  _move(_rows, oldIndex, newIndex),
            ),
          ),
          const SectionTitle('Own handles', sideMargin: 16, titleSmall: true),
          SizedBox(
            height: 72,
            child: ReorderableListView.builder(
              scrollDirection: Axis.horizontal,
              padding: const EdgeInsets.symmetric(horizontal: 16),
              buildDefaultDragHandles: false,
              itemCount: _cards.length,
              itemBuilder: _card,
              proxyDecorator:
                  (Widget child, int index, Animation<double> animation) =>
                      AnimatedBuilder(
                        animation: animation,
                        builder: (BuildContext context, Widget? child) =>
                            Transform.scale(
                              scale: 1 + 0.1 * animation.value,
                              child: child,
                            ),
                        child: child,
                      ),
              onReorderItem: (int oldIndex, int newIndex) =>
                  _move(_cards, oldIndex, newIndex),
            ),
          ),
        ],
      ),
    );
  }
}
