// The counterpart of examples/gallery/pages/ButtonsPage.qml.
//
// The buttons: TextButton, FilledButton (also tonal), OutlinedButton and the four variants
// of IconButton. Each row of label buttons has the button with and without an icon,
// enabled and disabled; the text buttons end with one whose icon stands after the label
// (iconAlignment); below the outlined ones, one in the error color of the scheme
// (foregroundColor and side). The last row of icon buttons are toggle buttons: a
// click selects them. The line at the top counts the clicks. The rows wrap when the window
// is narrower than a row, as on a phone.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class ButtonsPage extends StatefulWidget {
  const ButtonsPage({super.key});

  @override
  State<ButtonsPage> createState() => _ButtonsPageState();
}

class _ButtonsPageState extends State<ButtonsPage> {
  int _clicks = 0;

  void _click() => setState(() => ++_clicks);

  @override
  Widget build(BuildContext context) {
    final ColorScheme colorScheme = Theme.of(context).colorScheme;
    const Widget label = Text('Label');
    const Widget icon = Icon(Icons.add);
    return PageColumn(
      children: <Widget>[
        PageText('Clicks: $_clicks'),
        const SectionTitle('TextButton'),
        ButtonRow(
          children: <Widget>[
            TextButton(onPressed: _click, child: label),
            const TextButton(onPressed: null, child: label),
            TextButton.icon(onPressed: _click, icon: icon, label: label),
            TextButton.icon(onPressed: null, icon: icon, label: label),
            TextButton.icon(
              onPressed: _click,
              icon: icon,
              label: label,
              iconAlignment: IconAlignment.end,
            ),
          ],
        ),
        const SectionTitle('FilledButton'),
        ButtonRow(
          children: <Widget>[
            FilledButton(onPressed: _click, child: label),
            const FilledButton(onPressed: null, child: label),
            FilledButton.icon(onPressed: _click, icon: icon, label: label),
            FilledButton.icon(onPressed: null, icon: icon, label: label),
          ],
        ),
        const SectionTitle('FilledButton, tonal'),
        ButtonRow(
          children: <Widget>[
            FilledButton.tonal(onPressed: _click, child: label),
            const FilledButton.tonal(onPressed: null, child: label),
            FilledButton.tonalIcon(onPressed: _click, icon: icon, label: label),
            FilledButton.tonalIcon(onPressed: null, icon: icon, label: label),
          ],
        ),
        const SectionTitle('OutlinedButton'),
        ButtonRow(
          children: <Widget>[
            OutlinedButton(onPressed: _click, child: label),
            const OutlinedButton(onPressed: null, child: label),
            OutlinedButton.icon(onPressed: _click, icon: icon, label: label),
            OutlinedButton.icon(onPressed: null, icon: icon, label: label),
          ],
        ),
        // An outline and a label in a color of their own
        OutlinedButton(
          style: OutlinedButton.styleFrom(
            foregroundColor: colorScheme.error,
            side: BorderSide(color: colorScheme.error),
          ),
          onPressed: _click,
          child: const Text('Delete'),
        ),
        const SectionTitle(
          'IconButton: Standard, Filled, FilledTonal, Outlined',
        ),
        _IconRow(onClicked: _click),
        const SectionTitle('IconButton, disabled'),
        const _IconRow(),
        const SectionTitle('IconButton, checkable (a toggle button)'),
        _IconRow(onClicked: _click, checkable: true),
      ],
    );
  }
}

/// The four variants of the icon button. Without [onClicked] the buttons are
/// disabled. A [checkable] row holds toggle buttons: isSelected is false or
/// true, where a plain button has null.
class _IconRow extends StatefulWidget {
  const _IconRow({this.onClicked, this.checkable = false});

  final VoidCallback? onClicked;
  final bool checkable;

  @override
  State<_IconRow> createState() => _IconRowState();
}

enum _Variant { standard, filled, filledTonal, outlined }

class _IconRowState extends State<_IconRow> {
  final Set<_Variant> _selected = <_Variant>{};

  Widget _button(_Variant variant) {
    final VoidCallback? clicked = widget.onClicked;
    final VoidCallback? onPressed = clicked == null
        ? null
        : () {
            if (widget.checkable) {
              setState(() {
                if (!_selected.remove(variant)) {
                  _selected.add(variant);
                }
              });
            }
            clicked();
          };
    final bool? isSelected = widget.checkable
        ? _selected.contains(variant)
        : null;
    // The QML button's text is its name for assistive technology only
    const Widget icon = Icon(Icons.bookmark_border, semanticLabel: 'Bookmark');
    const Widget selectedIcon = Icon(Icons.bookmark, semanticLabel: 'Bookmark');
    return switch (variant) {
      _Variant.standard => IconButton(
        onPressed: onPressed,
        isSelected: isSelected,
        icon: icon,
        selectedIcon: selectedIcon,
      ),
      _Variant.filled => IconButton.filled(
        onPressed: onPressed,
        isSelected: isSelected,
        icon: icon,
        selectedIcon: selectedIcon,
      ),
      _Variant.filledTonal => IconButton.filledTonal(
        onPressed: onPressed,
        isSelected: isSelected,
        icon: icon,
        selectedIcon: selectedIcon,
      ),
      _Variant.outlined => IconButton.outlined(
        onPressed: onPressed,
        isSelected: isSelected,
        icon: icon,
        selectedIcon: selectedIcon,
      ),
    };
  }

  @override
  Widget build(BuildContext context) {
    return ButtonRow(
      children: <Widget>[for (final _Variant v in _Variant.values) _button(v)],
    );
  }
}
