// The counterpart of examples/gallery/pages/AppBarPage.qml.
//
// AppBar: a title alone, the back and close buttons, one, two and many actions, text
// buttons as actions, a centered and a start title, and a bar over a list that is
// scrolled under while the list is scrolled. The leading buttons are set by the page, not
// implied from a route; the gallery's header shows the automatic one. The platform chosen
// on the start page decides where the title stands and which back icon is shown.
//
// The bars are as wide as the page, the headings 16 from its edges, as on the Qt page.
// All section bars are primary: false (no top safe-area inset); only the gallery's own
// header is primary. The bars without a leading button have automaticallyImplyLeading
// false: the Qt bar has no route to imply one from, the original's would imply the back
// button of the page's route. BackButton and CloseButton are the widgets the bar would
// insert (app_bar.dart, _AppBarState.build); their onPressed does nothing, as the Qt
// page's clicked() does nothing: the original's default pops the route, which would leave
// the page. The Qt page's action buttons have a name for assistive technology and no
// tooltip (the style has no tooltips); here the names are the icons' semantic labels. The
// original's BackButton, CloseButton and PopupMenuButton always have a tooltip
// (action_buttons.dart:200-202, popup_menu.dart:1832): the menu button's is "More", the
// Qt button's name. The inline bars take no scroll notifications (notificationPredicate),
// so the page's own scrolling does not change their color; on the Qt page they have no
// scrollTarget. "Scrolled under" is a Scaffold of its own, 240 high, with its bar and a
// ListView: the original has no public way to force scrolledUnder. Its rows take no
// taps, as on the Qt page (no onTap: no press feedback).

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class AppBarPage extends StatelessWidget {
  const AppBarPage({super.key});

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      sideMargin: 0,
      children: <Widget>[
        const SectionTitle('Title only', titleSmall: true, sideMargin: 16),
        const _InlineBar(
          automaticallyImplyLeading: false,
          title: Text('Title'),
        ),
        const SectionTitle('Back button', titleSmall: true, sideMargin: 16),
        _InlineBar(leading: _back(), title: const Text('Details')),
        const SectionTitle('Close button', titleSmall: true, sideMargin: 16),
        _InlineBar(
          leading: CloseButton(onPressed: () {}),
          title: const Text('Edit'),
        ),
        const SectionTitle('One action', titleSmall: true, sideMargin: 16),
        _InlineBar(
          leading: _back(),
          title: const Text('Album'),
          actions: <Widget>[_action(Icons.settings, 'Settings')],
        ),
        const SectionTitle('Two actions', titleSmall: true, sideMargin: 16),
        _InlineBar(
          leading: _back(),
          title: const Text('Album'),
          actions: <Widget>[
            _action(Icons.bookmark_border, 'Bookmark'),
            PopupMenuButton<String>(
              icon: const Icon(Icons.more_vert),
              tooltip: 'More',
              itemBuilder: (_) => const <PopupMenuEntry<String>>[
                PopupMenuItem<String>(value: 'Rename', child: Text('Rename')),
                PopupMenuItem<String>(value: 'Delete', child: Text('Delete')),
              ],
            ),
          ],
        ),
        const SectionTitle('Many actions', titleSmall: true, sideMargin: 16),
        _InlineBar(
          leading: _back(),
          title: const Text('A long album title that does not fit'),
          actions: <Widget>[
            _action(Icons.play_arrow, 'Play'),
            _action(Icons.shuffle, 'Shuffle'),
            _action(Icons.queue_music, 'Queue'),
            _action(Icons.playlist_add, 'Add to playlist'),
            _action(Icons.info_outline, 'Info'),
          ],
        ),
        const SectionTitle('Text actions', titleSmall: true, sideMargin: 16),
        _InlineBar(
          automaticallyImplyLeading: false,
          title: const Text('Edit lyrics'),
          actions: <Widget>[
            TextButton(onPressed: () {}, child: const Text('Cancel')),
            TextButton(onPressed: () {}, child: const Text('Save')),
          ],
        ),
        const SectionTitle('Centred title', titleSmall: true, sideMargin: 16),
        const _InlineBar(
          automaticallyImplyLeading: false,
          title: Text('Centred'),
          centerTitle: true,
        ),
        const SectionTitle('Start title', titleSmall: true, sideMargin: 16),
        const _InlineBar(
          automaticallyImplyLeading: false,
          title: Text('Start'),
          centerTitle: false,
        ),
        const SectionTitle('Scrolled under', titleSmall: true, sideMargin: 16),
        // the bar over its list, 240 high together
        SizedBox(
          width: double.infinity,
          height: 240,
          child: Scaffold(
            appBar: AppBar(
              primary: false,
              automaticallyImplyLeading: false,
              title: const Text('Scroll the list'),
            ),
            body: ListView(
              children: <Widget>[
                for (int row = 1; row <= 30; ++row)
                  ListTile(title: Text('Row $row')),
              ],
            ),
          ),
        ),
      ],
    );
  }

  static Widget _back() => BackButton(onPressed: () {});

  // An action that does nothing, with the Qt button's text as its name
  static Widget _action(IconData icon, String name) => IconButton(
    onPressed: () {},
    icon: Icon(icon, semanticLabel: name),
  );
}

/// An app bar that lies in a section: not primary, and deaf to the page's
/// scrolling.
class _InlineBar extends StatelessWidget {
  const _InlineBar({
    this.leading,
    this.automaticallyImplyLeading = true,
    required this.title,
    this.actions,
    this.centerTitle,
  });

  final Widget? leading;
  final bool automaticallyImplyLeading;
  final Widget title;
  final List<Widget>? actions;
  final bool? centerTitle;

  @override
  Widget build(BuildContext context) {
    return SizedBox(
      width: double.infinity,
      child: AppBar(
        primary: false,
        notificationPredicate: (_) => false,
        leading: leading,
        automaticallyImplyLeading: automaticallyImplyLeading,
        title: title,
        actions: actions,
        centerTitle: centerTitle,
      ),
    );
  }
}
