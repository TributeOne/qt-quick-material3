// The counterpart of examples/gallery/pages/BottomAppBarPage.qml.
//
// BottomAppBar: a row of icon buttons, one area to tap over the whole content with an icon
// above a line of text, and a bar at the window's lower edge, which keeps its content out of
// the window's insets. The bars in the sections are not at that edge: the insets are taken
// away from around them, which is primary: false on the Qt page.
//
// The bar at the edge is the bottomNavigationBar of a Scaffold of its own, whose body is the
// page. The area to tap is an InkWell with the overlay color of the State Layer page:
// onSurface at the opacities of the Tokens page, as the Qt page's StateLayer has it. The
// icon buttons do nothing; their tooltips are also their names for assistive technology
// (icon_button.dart:905-906).

import 'package:material_ui/material_ui.dart';

import '../section.dart';
import 'tokens_page.dart';

class BottomAppBarPage extends StatefulWidget {
  const BottomAppBarPage({super.key});

  @override
  State<BottomAppBarPage> createState() => _BottomAppBarPageState();
}

class _BottomAppBarPageState extends State<BottomAppBarPage> {
  int _taps = 0;

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      body: PageColumn(
        sideMargin: 0,
        children: <Widget>[
          const SectionTitle(
            'Icon buttons',
            topMargin: 16,
            titleSmall: true,
            sideMargin: 16,
          ),
          _InlineBar(
            child: Row(
              children: <Widget>[
                _action(Icons.menu, 'Menu'),
                _action(Icons.search, 'Search'),
                _action(Icons.bookmark_border, 'Bookmark'),
                const Spacer(),
                _action(Icons.more_vert, 'More'),
              ],
            ),
          ),
          const SectionTitle(
            'One area to tap',
            topMargin: 16,
            titleSmall: true,
            sideMargin: 16,
          ),
          _InlineBar(
            child: _TapArea(
              icon: Icons.queue_music,
              text: 'Queue',
              onTap: () => setState(() => ++_taps),
            ),
          ),
          Padding(
            padding: const EdgeInsets.symmetric(horizontal: 16),
            child: PageText('Taps: $_taps'),
          ),
          const SectionTitle(
            "At the window's lower edge",
            topMargin: 16,
            titleSmall: true,
            sideMargin: 16,
          ),
          const Padding(
            padding: EdgeInsets.symmetric(horizontal: 16),
            child: PageText(
              'The bar below this page reaches under the home indicator.',
            ),
          ),
        ],
      ),
      bottomNavigationBar: BottomAppBar(
        child: Row(
          children: <Widget>[
            _action(Icons.play_arrow, 'Play'),
            const Expanded(child: Text('Title')),
            _action(Icons.info_outline, 'Info'),
          ],
        ),
      ),
    );
  }

  // A button that does nothing, with its tooltip
  static Widget _action(IconData icon, String tooltip) =>
      IconButton(onPressed: () {}, tooltip: tooltip, icon: Icon(icon));
}

/// A bar that lies in a section, away from the window's edges.
class _InlineBar extends StatelessWidget {
  const _InlineBar({required this.child});

  final Widget child;

  @override
  Widget build(BuildContext context) {
    return MediaQuery.removePadding(
      context: context,
      removeLeft: true,
      removeTop: true,
      removeRight: true,
      removeBottom: true,
      child: BottomAppBar(child: child),
    );
  }
}

/// An icon above a line of text in the middle of an area that takes one tap.
class _TapArea extends StatelessWidget {
  const _TapArea({required this.icon, required this.text, required this.onTap});

  final IconData icon;
  final String text;
  final VoidCallback onTap;

  static double _opacity(String name) =>
      TokensPage.opacities.firstWhere((entry) => entry.$1 == name).$2;

  @override
  Widget build(BuildContext context) {
    final Color layer = Theme.of(context).colorScheme.onSurface;
    return InkWell(
      onTap: onTap,
      overlayColor: WidgetStateProperty.resolveWith((Set<WidgetState> states) {
        if (states.contains(WidgetState.pressed)) {
          return layer.withValues(alpha: _opacity('pressedOpacity'));
        }
        if (states.contains(WidgetState.hovered)) {
          return layer.withValues(alpha: _opacity('hoverOpacity'));
        }
        if (states.contains(WidgetState.focused)) {
          return layer.withValues(alpha: _opacity('focusOpacity'));
        }
        return null;
      }),
      child: Center(
        child: Column(
          mainAxisSize: MainAxisSize.min,
          children: <Widget>[Icon(icon), Text(text)],
        ),
      ),
    );
  }
}
