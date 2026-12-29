// The counterpart of examples/gallery/pages/AppBarPage.qml.
//
// AppBar: a title alone, the back and close buttons, one, two and many actions, text
// buttons as actions, a centered and a start title, and a bar over a list that is
// scrolled under while the list is scrolled. SliverAppBar: the bars that follow their list,
// medium, large, with a flexible space and floating with a snap. The leading buttons are set by the page, not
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
// the page. The action buttons have a tooltip, which is also their name for assistive
// technology (icon_button.dart:905-906). BackButton and CloseButton show their own
// tooltips "Back" and "Close" (action_buttons.dart:199-201, 268-270), the menu button its
// set tooltip "More" in place of the default "Show menu" (popup_menu.dart:1832). The inline bars take no scroll notifications (notificationPredicate),
// so the page's own scrolling does not change their color; on the Qt page they have no
// scrollTarget. "Scrolled under" is a Scaffold of its own, 240 high, with its bar and a
// ListView: the original has no public way to force scrolledUnder. Its rows take no
// taps, as on the Qt page (no onTap: no press feedback). The sections of SliverAppBar are
// scroll views of their own, 320 high, whose list has no padding of the window: the Qt page
// has its lower inset at the end of the list.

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
            _action(Icons.queue_music, 'Add to queue'),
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
        const SectionTitle('Medium', titleSmall: true, sideMargin: 16),
        const _SliverPage(
          bar: SliverAppBar.medium(
            primary: false,
            automaticallyImplyLeading: false,
            title: Text('Songs'),
          ),
        ),
        const SectionTitle('Large', titleSmall: true, sideMargin: 16),
        const _SliverPage(
          bar: SliverAppBar.large(
            primary: false,
            automaticallyImplyLeading: false,
            title: Text('Songs'),
          ),
        ),
        const SectionTitle('Flexible space', titleSmall: true, sideMargin: 16),
        const _SliverPage(
          bar: SliverAppBar(
            primary: false,
            automaticallyImplyLeading: false,
            pinned: true,
            stretch: true,
            expandedHeight: 200,
            flexibleSpace: FlexibleSpaceBar(
              title: Text('Album'),
              background: _Background(),
            ),
          ),
        ),
        const SectionTitle(
          'Floating and snapping',
          titleSmall: true,
          sideMargin: 16,
        ),
        const _SliverPage(
          bar: SliverAppBar(
            primary: false,
            automaticallyImplyLeading: false,
            floating: true,
            snap: true,
            title: Text('Songs'),
          ),
        ),
      ],
    );
  }

  static Widget _back() => BackButton(onPressed: () {});

  // An action that does nothing, with its tooltip
  static Widget _action(IconData icon, String tooltip) =>
      IconButton(onPressed: () {}, tooltip: tooltip, icon: Icon(icon));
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

/// A list under a bar that follows it, 320 high together.
class _SliverPage extends StatelessWidget {
  const _SliverPage({required this.bar});

  final SliverAppBar bar;

  @override
  Widget build(BuildContext context) {
    return SizedBox(
      width: double.infinity,
      height: 320,
      child: CustomScrollView(
        // a scroll view of its own, not the page's
        primary: false,
        slivers: <Widget>[
          bar,
          SliverList.list(
            children: <Widget>[
              for (int row = 1; row <= 30; ++row)
                ListTile(title: Text('Row $row')),
            ],
          ),
        ],
      ),
    );
  }
}

/// A block with a line at its middle, which goes up more slowly than the list.
class _Background extends StatelessWidget {
  const _Background();

  @override
  Widget build(BuildContext context) {
    final ColorScheme colors = Theme.of(context).colorScheme;
    return ColoredBox(
      color: colors.tertiaryContainer,
      child: Center(
        child: ColoredBox(
          color: colors.tertiary,
          child: const SizedBox(width: double.infinity, height: 20),
        ),
      ),
    );
  }
}
