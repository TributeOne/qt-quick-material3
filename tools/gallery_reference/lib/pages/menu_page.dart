// The counterpart of examples/gallery/pages/MenuPage.qml.
//
// Menu: PopupMenuButton at the start and at the end of a row (the menu grows from the
// nearer edge), over and under its button, a menu with a separator and a disabled entry,
// a menu that scrolls, and a menu opened by a text button.
//
// The Qt side's Menu is the original's popup menu (showMenu), MenuItem its
// PopupMenuItem, MenuSeparator its PopupMenuDivider (src/material3/menu/). An entry's
// triggered() is the menu's onSelected, with the entry's text as its value. The Qt page
// names its buttons "More" for assistive technology; the original names an icon button by
// its tooltip, so the buttons here have the tooltip "More" in place of the default
// "Show menu" (popup_menu.dart:1832). The menu of the text button opens at the button's
// lower left corner, as the Qt page's popup(opener, 0, opener.height).

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class MenuPage extends StatefulWidget {
  const MenuPage({super.key});

  @override
  State<MenuPage> createState() => _MenuPageState();
}

class _MenuPageState extends State<MenuPage> {
  String _chosen = 'nothing yet';

  void _choose(String text) => setState(() => _chosen = text);

  static PopupMenuItem<String> _entry(String text, {bool enabled = true}) {
    return PopupMenuItem<String>(
      value: text,
      enabled: enabled,
      child: Text(text),
    );
  }

  /// Opens the menu that scrolls at the lower left corner of [opener]'s box.
  Future<void> _openScrolling(BuildContext opener) async {
    final RenderBox button = opener.findRenderObject()! as RenderBox;
    final RenderBox overlay =
        Navigator.of(opener).overlay!.context.findRenderObject()! as RenderBox;
    final Offset corner = button.localToGlobal(
      Offset(0, button.size.height),
      ancestor: overlay,
    );
    final String? text = await showMenu<String>(
      context: opener,
      position: RelativeRect.fromRect(
        Rect.fromLTWH(corner.dx, corner.dy, 0, 0),
        Offset.zero & overlay.size,
      ),
      items: <PopupMenuEntry<String>>[
        for (int index = 0; index < 30; ++index) _entry('Entry ${index + 1}'),
      ],
    );
    if (text != null && mounted) {
      _choose(text);
    }
  }

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      children: <Widget>[
        PageText('chosen: $_chosen'),
        const PageText(
          'PopupMenuButton, over the button, at the start and at the end',
        ),
        Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: <Widget>[
            PopupMenuButton<String>(
              tooltip: 'More',
              onSelected: _choose,
              itemBuilder: (_) => <PopupMenuEntry<String>>[
                _entry('Rename'),
                _entry('Duplicate'),
                const PopupMenuDivider(),
                _entry('Delete', enabled: false),
              ],
            ),
            PopupMenuButton<String>(
              tooltip: 'More',
              onSelected: _choose,
              itemBuilder: (_) => <PopupMenuEntry<String>>[
                _entry('Share'),
                _entry('An entry with a longer text'),
              ],
            ),
          ],
        ),
        const PageText('PopupMenuButton, under the button'),
        PopupMenuButton<String>(
          tooltip: 'More',
          position: PopupMenuPosition.under,
          onSelected: _choose,
          onCanceled: () => _choose('canceled'),
          itemBuilder: (_) => <PopupMenuEntry<String>>[
            _entry('First'),
            _entry('Second'),
          ],
        ),
        const PageText('a menu that scrolls, opened by a text button'),
        Builder(
          builder: (BuildContext opener) => TextButton(
            onPressed: () => _openScrolling(opener),
            child: const Text('Open'),
          ),
        ),
        const PageText('a separator in a layout'),
        const PopupMenuDivider(),
      ],
    );
  }
}
