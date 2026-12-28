// The counterpart of examples/gallery/pages/CarouselPage.qml.
//
// CarouselView: items of one length, items by weights that snap and that buttons go through, a
// round without an end, items that take their own taps, and a vertical one.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class CarouselPage extends StatefulWidget {
  const CarouselPage({super.key});

  @override
  State<CarouselPage> createState() => _CarouselPageState();
}

class _CarouselPageState extends State<CarouselPage> {
  final CarouselController _weighted = CarouselController(initialItem: 1);
  int _taps = 0;
  int _lastTapped = 0;
  int _marked = 0;
  int _leading = 0;

  @override
  void dispose() {
    _weighted.dispose();
    super.dispose();
  }

  void _tapped(int index) => setState(() {
    _taps++;
    _lastTapped = index + 1;
  });

  List<Widget> _tiles(int count, {bool button = false}) => <Widget>[
    for (int i = 0; i < count; i++)
      _Tile(index: i, onMark: button ? _mark : null),
  ];

  void _mark() => setState(() => _marked++);

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      spacing: 16,
      children: <Widget>[
        const SectionTitle(
          'One length, the last one seen at least 60',
          topMargin: 0,
          titleSmall: true,
        ),
        SizedBox(
          height: 160,
          child: CarouselView(
            itemExtent: 220,
            shrinkExtent: 60,
            onTap: _tapped,
            children: _tiles(1000),
          ),
        ),
        PageText('Taps: $_taps, the last on item $_lastTapped'),
        const SectionTitle(
          'A large item between two small ones, snapping',
          topMargin: 16,
          titleSmall: true,
        ),
        SizedBox(
          height: 160,
          child: CarouselView.weighted(
            flexWeights: const <int>[1, 6, 1],
            controller: _weighted,
            itemSnapping: true,
            onTap: _tapped,
            onIndexChanged: (int index) => setState(() => _leading = index),
            children: _tiles(10),
          ),
        ),
        Row(
          spacing: 16,
          children: <Widget>[
            TextButton(
              onPressed: () => _weighted.animateToItem(0),
              child: const Text('First'),
            ),
            TextButton(
              onPressed: () => _weighted.animateToItem(5),
              child: const Text('Sixth'),
            ),
          ],
        ),
        PageText('At the edge: ${_leading + 1}'),
        const SectionTitle(
          'Four lengths, up to the last item in full',
          topMargin: 16,
          titleSmall: true,
        ),
        SizedBox(
          height: 160,
          child: CarouselView.weighted(
            flexWeights: const <int>[4, 3, 2, 1],
            consumeMaxWeight: false,
            onTap: _tapped,
            children: _tiles(10),
          ),
        ),
        const SectionTitle('Round and round', topMargin: 16, titleSmall: true),
        SizedBox(
          height: 160,
          child: CarouselView(
            infinite: true,
            itemExtent: 180,
            itemSnapping: true,
            onTap: _tapped,
            children: _tiles(5),
          ),
        ),
        const SectionTitle(
          'The items take their own taps',
          topMargin: 16,
          titleSmall: true,
        ),
        SizedBox(
          height: 160,
          child: CarouselView(
            itemExtent: 220,
            enableSplash: false,
            onTap: _tapped,
            children: _tiles(5, button: true),
          ),
        ),
        PageText('Marked: $_marked'),
        const SectionTitle('Vertical', topMargin: 16, titleSmall: true),
        SizedBox(
          height: 320,
          child: CarouselView.weighted(
            flexWeights: const <int>[1, 3, 1],
            scrollDirection: Axis.vertical,
            onTap: _tapped,
            children: _tiles(8),
          ),
        ),
      ],
    );
  }
}

class _Tile extends StatelessWidget {
  const _Tile({required this.index, this.onMark});

  final int index;
  final VoidCallback? onMark;

  @override
  Widget build(BuildContext context) {
    final ThemeData theme = Theme.of(context);
    final ColorScheme colors = theme.colorScheme;
    return ColoredBox(
      color: <Color>[
        colors.primaryContainer,
        colors.secondaryContainer,
        colors.tertiaryContainer,
      ][index % 3],
      // the content keeps its size while the item gets shorter
      child: OverflowBox(
        alignment: AlignmentDirectional.topStart,
        minWidth: 0,
        minHeight: 0,
        maxWidth: double.infinity,
        maxHeight: double.infinity,
        child: Padding(
          padding: const EdgeInsets.all(16),
          child: Column(
            mainAxisSize: MainAxisSize.min,
            crossAxisAlignment: CrossAxisAlignment.start,
            children: <Widget>[
              Text(
                'Item ${index + 1}',
                style: theme.textTheme.titleMedium!.copyWith(
                  color: colors.onSurface,
                ),
              ),
              if (onMark != null)
                Padding(
                  padding: const EdgeInsets.only(top: 32),
                  child: FilledButton(
                    onPressed: onMark,
                    child: const Text('Mark'),
                  ),
                ),
            ],
          ),
        ),
      ),
    );
  }
}
