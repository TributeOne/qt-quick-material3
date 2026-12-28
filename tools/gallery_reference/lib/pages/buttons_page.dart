// The counterpart of examples/gallery/pages/ButtonsPage.qml.
//
// The buttons: TextButton, FilledButton (also tonal), OutlinedButton, ElevatedButton, the
// four variants of IconButton and, at the end, two of FloatingActionButton, with and without
// an icon. Each row of label buttons has the button with and without an icon, enabled and
// disabled; the text buttons end with one whose icon stands after the label (iconAlignment);
// below the outlined ones, one in the error color of the scheme (foregroundColor and side),
// and a row of label buttons that are toggle buttons: a click selects them. The last row of
// icon buttons are toggle buttons too, and below them one whose icon turns from play to pause
// (AnimatedIcon), its shape with it, with a click. The line at the top counts the clicks. The
// rows wrap when the window is narrower than a row, as on a phone.
//
// The switch at the top gives the buttons their Material 3 Expressive form (the variant of
// the six component themes around the page's content), and the three segmented buttons
// below it choose the size and the shape of that form (sizeVariant, shapeVariant of the
// themes' style) and the width of the icon buttons (iconButtonWidth); they do nothing
// while the switch is off. A FloatingActionButton has neither sizes nor shapes to choose.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class ButtonsPage extends StatefulWidget {
  const ButtonsPage({super.key});

  @override
  State<ButtonsPage> createState() => _ButtonsPageState();
}

enum _Toggle { filled, tonal, outlined, elevated }

class _ButtonsPageState extends State<ButtonsPage> {
  // The text beside the switch, which is also the switch's name
  static const String _expressiveSwitchText = 'Material 3 Expressive';

  int _clicks = 0;
  bool _expressive = false;
  ButtonSizeVariant _size = ButtonSizeVariant.small;
  ButtonShapeVariant _shape = ButtonShapeVariant.round;
  IconButtonWidthVariant _width = IconButtonWidthVariant.standard;
  final Set<_Toggle> _selected = <_Toggle>{};

  void _click() => setState(() => ++_clicks);

  // A click selects a toggle button, which Qt's template does by itself
  void _toggle(_Toggle button) {
    setState(() {
      if (!_selected.remove(button)) {
        _selected.add(button);
      }
      ++_clicks;
    });
  }

  @override
  Widget build(BuildContext context) {
    final StyleVariant variant = _expressive
        ? StyleVariant.material3Expressive
        : StyleVariant.material3;
    final style = ButtonStyle(sizeVariant: _size, shapeVariant: _shape);
    return TextButtonTheme(
      data: TextButtonThemeData(variant: variant, style: style),
      child: FilledButtonTheme(
        data: FilledButtonThemeData(variant: variant, style: style),
        child: OutlinedButtonTheme(
          data: OutlinedButtonThemeData(variant: variant, style: style),
          child: ElevatedButtonTheme(
            data: ElevatedButtonThemeData(variant: variant, style: style),
            child: IconButtonTheme(
              data: IconButtonThemeData(
                variant: variant,
                style: style.copyWith(iconButtonWidth: _width),
              ),
              child: FloatingActionButtonTheme(
                data: FloatingActionButtonThemeData(variant: variant),
                // below the themes, which the buttons look up from their own place
                child: Builder(builder: _buildPage),
              ),
            ),
          ),
        ),
      ),
    );
  }

  Widget _buildPage(BuildContext context) {
    final ColorScheme colorScheme = Theme.of(context).colorScheme;
    const Widget label = Text('Label');
    const Widget icon = Icon(Icons.add);
    return PageColumn(
      children: <Widget>[
        // The switch draws no label: the text beside it
        Row(
          spacing: 16,
          children: <Widget>[
            Semantics(
              label: _expressiveSwitchText,
              child: Switch(
                value: _expressive,
                onChanged: (bool value) => setState(() => _expressive = value),
              ),
            ),
            const Expanded(
              child: ExcludeSemantics(child: PageText(_expressiveSwitchText)),
            ),
          ],
        ),
        // The port's segments stay Material 3 under an Expressive theme, as these do
        // (segmented_button.dart:716)
        SegmentedButton<ButtonSizeVariant>(
          segments: const <ButtonSegment<ButtonSizeVariant>>[
            ButtonSegment<ButtonSizeVariant>(
              value: ButtonSizeVariant.xSmall,
              label: Text('XS'),
            ),
            ButtonSegment<ButtonSizeVariant>(
              value: ButtonSizeVariant.small,
              label: Text('S'),
            ),
            ButtonSegment<ButtonSizeVariant>(
              value: ButtonSizeVariant.medium,
              label: Text('M'),
            ),
            ButtonSegment<ButtonSizeVariant>(
              value: ButtonSizeVariant.large,
              label: Text('L'),
            ),
            ButtonSegment<ButtonSizeVariant>(
              value: ButtonSizeVariant.xLarge,
              label: Text('XL'),
            ),
          ],
          selected: <ButtonSizeVariant>{_size},
          onSelectionChanged: _expressive
              ? (Set<ButtonSizeVariant> selected) =>
                    setState(() => _size = selected.first)
              : null,
        ),
        SegmentedButton<ButtonShapeVariant>(
          segments: const <ButtonSegment<ButtonShapeVariant>>[
            ButtonSegment<ButtonShapeVariant>(
              value: ButtonShapeVariant.round,
              label: Text('Round'),
            ),
            ButtonSegment<ButtonShapeVariant>(
              value: ButtonShapeVariant.square,
              label: Text('Square'),
            ),
          ],
          selected: <ButtonShapeVariant>{_shape},
          onSelectionChanged: _expressive
              ? (Set<ButtonShapeVariant> selected) =>
                    setState(() => _shape = selected.first)
              : null,
        ),
        SegmentedButton<IconButtonWidthVariant>(
          segments: const <ButtonSegment<IconButtonWidthVariant>>[
            ButtonSegment<IconButtonWidthVariant>(
              value: IconButtonWidthVariant.narrow,
              label: Text('Narrow'),
            ),
            ButtonSegment<IconButtonWidthVariant>(
              value: IconButtonWidthVariant.standard,
              label: Text('Standard'),
            ),
            ButtonSegment<IconButtonWidthVariant>(
              value: IconButtonWidthVariant.wide,
              label: Text('Wide'),
            ),
          ],
          selected: <IconButtonWidthVariant>{_width},
          onSelectionChanged: _expressive
              ? (Set<IconButtonWidthVariant> selected) =>
                    setState(() => _width = selected.first)
              : null,
        ),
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
        const SectionTitle('ElevatedButton'),
        ButtonRow(
          children: <Widget>[
            ElevatedButton(onPressed: _click, child: label),
            const ElevatedButton(onPressed: null, child: label),
            ElevatedButton.icon(onPressed: _click, icon: icon, label: label),
            ElevatedButton.icon(onPressed: null, icon: icon, label: label),
          ],
        ),
        const SectionTitle(
          'FilledButton, tonal, OutlinedButton, ElevatedButton, checkable (toggle buttons)',
        ),
        ButtonRow(
          children: <Widget>[
            FilledButton(
              onPressed: () => _toggle(_Toggle.filled),
              isSelected: _selected.contains(_Toggle.filled),
              child: label,
            ),
            FilledButton.tonal(
              onPressed: () => _toggle(_Toggle.tonal),
              isSelected: _selected.contains(_Toggle.tonal),
              child: label,
            ),
            OutlinedButton(
              onPressed: () => _toggle(_Toggle.outlined),
              isSelected: _selected.contains(_Toggle.outlined),
              child: label,
            ),
            ElevatedButton(
              onPressed: () => _toggle(_Toggle.elevated),
              isSelected: _selected.contains(_Toggle.elevated),
              child: label,
            ),
          ],
        ),
        const SectionTitle(
          'IconButton: Standard, Filled, FilledTonal, Outlined',
        ),
        _IconRow(onClicked: _click),
        const SectionTitle('IconButton, disabled'),
        const _IconRow(),
        const SectionTitle('IconButton, checkable (a toggle button)'),
        _IconRow(onClicked: _click, checkable: true),
        const SectionTitle('IconButton with an AnimatedIcon'),
        _PlayButton(onClicked: _click),
        const SectionTitle('FloatingActionButton'),
        ButtonRow(
          children: <Widget>[
            // (several on one page: no hero)
            FloatingActionButton.extended(
              heroTag: null,
              onPressed: _click,
              label: label,
            ),
            FloatingActionButton.extended(
              heroTag: null,
              onPressed: _click,
              icon: icon,
              label: label,
            ),
          ],
        ),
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

/// The filled icon button whose icon turns from play to pause, and whose shape
/// changes with it.
class _PlayButton extends StatefulWidget {
  const _PlayButton({required this.onClicked});

  final VoidCallback onClicked;

  @override
  State<_PlayButton> createState() => _PlayButtonState();
}

class _PlayButtonState extends State<_PlayButton>
    with SingleTickerProviderStateMixin {
  late final AnimationController _progress = AnimationController(vsync: this);
  bool _playing = false;

  @override
  void dispose() {
    _progress.dispose();
    super.dispose();
  }

  void _toggle() {
    setState(() => _playing = !_playing);
    // the time and the curve of the button's shape
    _progress.animateTo(
      _playing ? 1 : 0,
      duration: kThemeChangeDuration,
      curve: Curves.fastOutSlowIn,
    );
    widget.onClicked();
  }

  @override
  Widget build(BuildContext context) {
    return IconButton.filled(
      style: ButtonStyle(
        shapeVariant: _playing
            ? ButtonShapeVariant.square
            : ButtonShapeVariant.round,
      ),
      onPressed: _toggle,
      icon: AnimatedIcon(
        icon: AnimatedIcons.play_pause,
        progress: _progress,
        semanticLabel: _playing ? 'Pause' : 'Play',
      ),
    );
  }
}
