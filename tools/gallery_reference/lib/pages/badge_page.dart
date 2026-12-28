// The counterpart of examples/gallery/pages/BadgePage.qml.
//
// Badge: the small and the large one on an icon, a count that the buttons change, on icon
// buttons, which take the taps on the badge, at other places, and with colors and sizes of its
// own. The switch takes the badges of the first section away.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class BadgePage extends StatefulWidget {
  const BadgePage({super.key});

  @override
  State<BadgePage> createState() => _BadgePageState();
}

class _BadgePageState extends State<BadgePage> {
  bool _visible = true;
  int _count = 98;
  int _taps = 0;

  void _tap() => setState(() => ++_taps);

  @override
  Widget build(BuildContext context) {
    final ColorScheme colors = Theme.of(context).colorScheme;
    return PageColumn(
      spacing: 16,
      children: <Widget>[
        const SectionTitle('On an icon', topMargin: 0, titleSmall: true),
        Row(
          spacing: 32,
          children: <Widget>[
            Badge(isLabelVisible: _visible, child: const Icon(Icons.mail)),
            Badge(
              isLabelVisible: _visible,
              label: const Text('3'),
              child: const Icon(Icons.notifications),
            ),
            Badge(
              isLabelVisible: _visible,
              label: const Text('new'),
              child: const Icon(Icons.album),
            ),
            Semantics(
              label: 'Badges are visible',
              child: Switch(
                value: _visible,
                onChanged: (bool value) => setState(() => _visible = value),
              ),
            ),
          ],
        ),
        const SectionTitle(
          'A count, at most 99',
          topMargin: 16,
          titleSmall: true,
        ),
        Row(
          spacing: 32,
          children: <Widget>[
            Badge.count(
              count: _count,
              maxCount: 99,
              child: const Icon(Icons.mail),
            ),
            OutlinedButton(
              onPressed: _count > 0 ? () => setState(() => --_count) : null,
              child: const Text('Less'),
            ),
            OutlinedButton(
              onPressed: () => setState(() => ++_count),
              child: const Text('More'),
            ),
          ],
        ),
        const SectionTitle(
          'In an icon button',
          topMargin: 16,
          titleSmall: true,
        ),
        Row(
          spacing: 16,
          children: <Widget>[
            IconButton(
              tooltip: 'Mail',
              onPressed: _tap,
              icon: const Badge(child: Icon(Icons.mail)),
            ),
            IconButton.filledTonal(
              tooltip: 'Notifications',
              onPressed: _tap,
              icon: const Badge(
                label: Text('12'),
                child: Icon(Icons.notifications),
              ),
            ),
          ],
        ),
        PageText('Taps: $_taps'),
        const SectionTitle('At other places', topMargin: 16, titleSmall: true),
        const Row(
          spacing: 32,
          children: <Widget>[
            Badge(
              alignment: AlignmentDirectional.topStart,
              child: Icon(Icons.mail),
            ),
            Badge(
              alignment: AlignmentDirectional.bottomEnd,
              label: Text('3'),
              child: Icon(Icons.mail),
            ),
            Badge(
              offset: Offset(10, -8),
              label: Text('3'),
              child: Icon(Icons.mail),
            ),
          ],
        ),
        const SectionTitle(
          'Own colors and sizes, and without an icon',
          topMargin: 16,
          titleSmall: true,
        ),
        Row(
          spacing: 32,
          children: <Widget>[
            Badge(
              backgroundColor: colors.primary,
              smallSize: 12,
              child: const Icon(Icons.mail),
            ),
            Badge(
              backgroundColor: colors.tertiaryContainer,
              textColor: colors.onTertiaryContainer,
              textStyle: Theme.of(context).textTheme.titleSmall,
              largeSize: 24,
              padding: const EdgeInsets.symmetric(horizontal: 8),
              label: const Text('12'),
              child: const Icon(Icons.mail),
            ),
            const Badge(label: Text('new')),
          ],
        ),
      ],
    );
  }
}
