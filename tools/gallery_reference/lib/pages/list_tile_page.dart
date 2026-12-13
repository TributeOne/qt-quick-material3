// The counterpart of examples/gallery/pages/ListTilePage.qml.
//
// ListTile and SwitchListTile: tiles of one, two and three lines, with icons before and
// after the texts, selected, disabled and dimmed, one with texts at its sides, one in colors of the app, one that only shows
// something, one with buttons as its subtitle, one with a drag handle, and one with a
// switch. A tap on the selectable tile selects it; a tap on the switch tile toggles its
// switch. A tile that does nothing on a tap is not interactive: the original gives a tile
// without onTap no feedback.
// Below them the rows the Qt side's ItemDelegate ports: with a text, with an icon,
// highlighted (a tap changes it), disabled, and one with content of its own.
//
// The Qt side's interactive false is the original's tile without onTap (ListTile.qml).
// The tiles the Qt page leaves interactive without a handler, the error-colored tile, the
// disabled ones and the item delegates, have an empty onTap here. The Qt side's
// ItemDelegate is the row of a one-line ListTile (src/material3/itemdelegate/
// ItemDelegate.qml): text is the title, icon.name the leading icon, highlighted is
// selected. The one with content of its own is a ListTile with the same parts: the square
// as leading, the two labels as title and subtitle (the Qt page gives them the tile's
// styles, bodyLarge in onSurface or primary and bodyMedium in onSurfaceVariant), the
// button as trailing.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class ListTilePage extends StatefulWidget {
  const ListTilePage({super.key});

  @override
  State<ListTilePage> createState() => _ListTilePageState();
}

class _ListTilePageState extends State<ListTilePage> {
  bool _selected = true;
  bool _switchOn = false;
  bool _highlighted = true;

  // a tap that the page does not handle
  static void _ignore() {}

  @override
  Widget build(BuildContext context) {
    final ColorScheme scheme = Theme.of(context).colorScheme;
    const Widget bookmark = Icon(Icons.bookmark_border);
    return PageColumn(
      margin: 0,
      spacing: 0,
      children: <Widget>[
        const ListTile(title: Text('One line')),
        const ListTile(
          title: Text('Two lines'),
          subtitle: Text('Supporting text'),
        ),
        const ListTile(
          isThreeLine: true,
          title: Text('Three lines'),
          subtitle: Text('Supporting text\nSecond line'),
        ),
        const ListTile(
          title: Text('Leading and trailing'),
          subtitle: Text('An icon on each side'),
          leading: bookmark,
          trailing: Icon(Icons.more_vert),
        ),
        ListTile(
          selected: _selected,
          title: const Text('Selectable'),
          subtitle: const Text('Tap to change'),
          onTap: () => setState(() => _selected = !_selected),
          leading: bookmark,
        ),
        const ListTile(
          dense: true,
          title: Text('Dense'),
          subtitle: Text('Supporting text'),
        ),
        const ListTile(
          onTap: _ignore,
          enabled: false,
          title: Text('Disabled'),
          subtitle: Text('Supporting text'),
          leading: bookmark,
        ),
        // looks disabled, and the button in it works
        ListTile(
          onTap: _ignore,
          enabled: false,
          title: const Text('Dimmed'),
          subtitle: const Text('The button works'),
          trailing: IconButton(
            onPressed: _ignore,
            icon: const Icon(Icons.delete, semanticLabel: 'Remove'),
          ),
        ),
        const ListTile(
          title: Text('Texts at the sides'),
          leading: Text('12'),
          trailing: Text('3:20'),
        ),
        ListTile(
          onTap: _ignore,
          title: const Text('Delete'),
          // the colors of the app for the texts and the icons
          textColor: scheme.error,
          iconColor: scheme.error,
          leading: const Icon(Icons.delete),
        ),
        // a row that only shows something: no tap, no state, enabled colors
        const ListTile(
          title: Text('Format'),
          subtitle: Text('Lossless, 24-bit'),
        ),
        ListTile(
          title: const Text('With buttons'),
          // items in place of the subtitle: a row of buttons
          subtitle: Row(
            mainAxisSize: MainAxisSize.min,
            spacing: 8,
            children: <Widget>[
              TextButton(onPressed: _ignore, child: const Text('Reply')),
              TextButton(onPressed: _ignore, child: const Text('Archive')),
            ],
          ),
        ),
        const ListTile(
          title: Text('Reorder'),
          subtitle: Text('A handle at the end'),
          trailing: Icon(Icons.drag_handle),
        ),
        SwitchListTile(
          value: _switchOn,
          onChanged: (bool on) => setState(() => _switchOn = on),
          title: const Text('With a switch'),
          subtitle: Text(_switchOn ? 'On' : 'Off'),
          secondary: bookmark,
        ),
        const ListTile(onTap: _ignore, title: Text('Item delegate')),
        const ListTile(
          onTap: _ignore,
          title: Text('With an icon'),
          leading: Icon(Icons.inbox),
        ),
        ListTile(
          selected: _highlighted,
          title: Text(_highlighted ? 'Highlighted' : 'Not highlighted'),
          leading: const Icon(Icons.star_border),
          onTap: () => setState(() => _highlighted = !_highlighted),
        ),
        const ListTile(
          onTap: _ignore,
          enabled: false,
          title: Text('Disabled'),
          leading: Icon(Icons.inbox),
        ),
        // Content of its own: the parts of a tile, which read enabled and selected
        ListTile(
          onTap: _ignore,
          leading: Container(
            width: 40,
            height: 40,
            decoration: BoxDecoration(
              color: scheme.secondaryContainer,
              borderRadius: const BorderRadius.all(Radius.circular(4)),
            ),
          ),
          title: const Text('Own content', overflow: TextOverflow.ellipsis),
          subtitle: const Text(
            'Two labels and a button',
            overflow: TextOverflow.ellipsis,
          ),
          trailing: IconButton(
            onPressed: _ignore,
            icon: const Icon(Icons.more_vert, semanticLabel: 'More'),
          ),
        ),
      ],
    );
  }
}
