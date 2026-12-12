// The counterpart of examples/gallery/pages/IconsPage.qml.
//
// Every icon of the original's class Icons with its name, filtered by the text in the
// field. The grid makes only the items it shows; the field and the size are its header,
// which scrolls away with the grid, as the other pages scroll as a whole.
//
// The original has no list of its icons that an app can read: lib/icon_list.dart is
// generated from its icons.dart (gen_icon_list.py) with the names of the Qt side's
// IconData.names, in the same order. The size slider is Qt's Basic Slider on the Qt page
// (the style has no Slider yet, docs/decisions/0007); here it is the original's Slider
// with a step of 1. The names break between any two characters (the Qt page's
// Text.WrapAnywhere): a zero-width space stands between them.

import 'package:material_ui/material_ui.dart';

import '../icon_list.dart';
import '../section.dart';
import '../values.dart';

class IconsPage extends StatefulWidget {
  const IconsPage({super.key});

  @override
  State<IconsPage> createState() => _IconsPageState();
}

class _IconsPageState extends State<IconsPage> {
  String _search = '';
  double _size = 24;

  List<(String, IconData)> _iconsContaining(String text) {
    final String wanted = text.trim().toLowerCase().replaceAll(' ', '_');
    if (wanted.isEmpty) {
      return iconList;
    }
    return <(String, IconData)>[
      for (final (String, IconData) icon in iconList)
        if (icon.$1.contains(wanted)) icon,
    ];
  }

  @override
  Widget build(BuildContext context) {
    final List<(String, IconData)> icons = _iconsContaining(_search);
    return LayoutBuilder(
      builder: (BuildContext context, BoxConstraints constraints) {
        // as many columns of at least 88 as fit, sharing the width
        final int columns = ((constraints.maxWidth - 32) / 88).floor().clamp(
          1,
          1 << 16,
        );
        return CustomScrollView(
          slivers: <Widget>[
            SliverPadding(
              padding: const EdgeInsets.fromLTRB(16, 16, 16, 12),
              sliver: SliverToBoxAdapter(
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.stretch,
                  spacing: 12,
                  children: <Widget>[
                    TextField(
                      decoration: const InputDecoration(
                        hintText: 'Search by name',
                      ),
                      autocorrect: false,
                      enableSuggestions: false,
                      onChanged: (String text) =>
                          setState(() => _search = text),
                    ),
                    Row(
                      spacing: 12,
                      children: <Widget>[
                        const PageText('Size'),
                        Expanded(
                          child: Slider(
                            value: _size,
                            min: 18,
                            max: 48,
                            divisions: 30,
                            onChanged: (double size) =>
                                setState(() => _size = size),
                          ),
                        ),
                        PageText(qmlNumber(_size)),
                      ],
                    ),
                    PageText('${icons.length} of ${iconList.length} icons'),
                  ],
                ),
              ),
            ),
            SliverPadding(
              padding: const EdgeInsets.fromLTRB(16, 0, 16, 16),
              sliver: SliverGrid.builder(
                gridDelegate: SliverGridDelegateWithFixedCrossAxisCount(
                  crossAxisCount: columns,
                  mainAxisExtent: 96,
                ),
                itemCount: icons.length,
                itemBuilder: (BuildContext context, int index) => _Cell(
                  name: icons[index].$1,
                  icon: icons[index].$2,
                  size: _size,
                ),
              ),
            ),
          ],
        );
      },
    );
  }
}

/// A cell of the grid: the icon in the middle of the room of the largest size
/// (48), and below it its name in 10 pixels, at most three lines.
class _Cell extends StatelessWidget {
  const _Cell({required this.name, required this.icon, required this.size});

  final String name;
  final IconData icon;
  final double size;

  @override
  Widget build(BuildContext context) {
    final TextStyle style = Theme.of(context).textTheme.bodyMedium!
        .copyWith(fontSize: 10);
    return Stack(
      children: <Widget>[
        Positioned(
          left: 0,
          right: 0,
          top: (48 - size) / 2,
          child: Center(child: Icon(icon, size: size)),
        ),
        Positioned(
          left: 2,
          right: 2,
          top: 52,
          height: 40,
          child: Text(
            name.split('').join('\u200B'),
            style: style,
            textAlign: TextAlign.center,
            maxLines: 3,
            overflow: TextOverflow.ellipsis,
          ),
        ),
      ],
    );
  }
}
