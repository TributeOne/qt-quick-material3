// The counterpart of examples/gallery/pages/TooltipPage.qml.
//
// Tooltip: icon buttons with a tooltip, menu buttons with the default and a set tooltip, a
// tooltip around a button and around a bare icon, tooltips near the left, right and bottom
// edges, a long message that wraps, and a tooltip shown by a tap. A tooltip shows while the
// mouse hovers its target and after a long press on a touch screen; a press elsewhere hides
// it.
//
// The icon buttons have the tooltip as IconButton.tooltip, which is also their name for
// assistive technology (icon_button.dart:905-906). The first menu button has no tooltip of
// its own and shows the original's default, MaterialLocalizations.showMenuTooltip "Show
// menu" (popup_menu.dart:1832, material_localizations.dart:1110). The original positions a
// tooltip with positionDependentBox (flutter 3.47.9 painting/geometry.dart:41-67): 24 below
// the centre of its target, above it when it does not fit below with a margin of 10 to the
// window, centred on the target and kept 10 from the window's sides. "Bottom of the page" is
// the last item of the page: scrolled to the end, its tooltip does not fit below and shows
// above. A tooltip is laid out with the window's loosened size (raw_tooltip.dart:914) and no
// margin of its own (tooltip.dart:427): the long message is as wide as the window and,
// wider than the window less two margins of 10, centred in it, so it reaches the window's
// edges. Its text is aligned to the start (tooltip.dart:435). A long press shows the
// tooltip and does not press the button. "Trigger tap" is a Tooltip with
// TooltipTriggerMode.tap around a bare icon, which shows it on a tap. Around an enabled
// IconButton (which has no trigger mode of its own) a tap would press the button and show no
// tooltip, and a long press none either: the tooltip's tap recognizer joins the gesture
// arena from a Listener above the button (flutter 3.47.9 widgets/raw_tooltip.dart:643-659,
// 880), after the button's InkWell, whose recognizer wins the tap; that case is ported and
// tested on the Qt side, not shown on the page.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class TooltipPage extends StatelessWidget {
  const TooltipPage({super.key});

  static const String _longMessage =
      'This tooltip carries a long message that does not fit on one line, so it '
      'wraps inside the tooltip and the tooltip grows as wide as the window.';

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      children: <Widget>[
        const SectionTitle('Icon buttons', topMargin: 16, titleSmall: true),
        ButtonRow(
          children: <Widget>[
            _button(Icons.play_arrow, 'Play'),
            _button(Icons.shuffle, 'Shuffle'),
            _button(Icons.settings, 'Settings'),
          ],
        ),
        const SectionTitle('Menu button', topMargin: 16, titleSmall: true),
        const ButtonRow(
          children: <Widget>[
            _MenuButton(),
            _MenuButton(tooltip: 'More'),
          ],
        ),
        const SectionTitle('Around a widget', topMargin: 16, titleSmall: true),
        ButtonRow(
          children: <Widget>[
            Tooltip(
              message: 'Plays the lyrics half a second later',
              child: OutlinedButton(
                onPressed: () {},
                child: const Text('Later by 0.5 s'),
              ),
            ),
            Tooltip(
              message: 'Matched',
              child: Icon(
                Icons.check_circle,
                color: Theme.of(context).colorScheme.primary,
              ),
            ),
          ],
        ),
        const SectionTitle('Near the edges', topMargin: 16, titleSmall: true),
        Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: <Widget>[
            _button(Icons.first_page, 'Left edge'),
            _button(Icons.last_page, 'Right edge'),
          ],
        ),
        const SectionTitle('Long message', topMargin: 16, titleSmall: true),
        _button(Icons.info_outline, _longMessage),
        const SectionTitle('Trigger tap', topMargin: 16, titleSmall: true),
        const Tooltip(
          message: 'Shown by a tap',
          triggerMode: TooltipTriggerMode.tap,
          child: Icon(Icons.help_outline),
        ),
        // the end of the page: its tooltip flips above
        _button(Icons.vertical_align_bottom, 'Bottom of the page'),
      ],
    );
  }

  // An icon button that does nothing, with its tooltip
  static Widget _button(IconData icon, String tooltip) =>
      IconButton(onPressed: () {}, tooltip: tooltip, icon: Icon(icon));
}

/// A menu button with the entries "Rename" and "Delete", with [tooltip] or
/// the original's default.
class _MenuButton extends StatelessWidget {
  const _MenuButton({this.tooltip});

  final String? tooltip;

  @override
  Widget build(BuildContext context) {
    return PopupMenuButton<String>(
      tooltip: tooltip,
      itemBuilder: (_) => const <PopupMenuEntry<String>>[
        PopupMenuItem<String>(value: 'Rename', child: Text('Rename')),
        PopupMenuItem<String>(value: 'Delete', child: Text('Delete')),
      ],
    );
  }
}
