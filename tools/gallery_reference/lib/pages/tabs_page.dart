// The counterpart of examples/gallery/pages/TabsPage.qml.
//
// TabBar: a primary and a secondary bar, icons with and without a text, a bar that scrolls,
// and one whose last tab joins and leaves. Below each a line names the chosen tab.
//
// Each bar has a DefaultTabController of its own, which takes a new number of tabs.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class TabsPage extends StatefulWidget {
  const TabsPage({super.key});

  @override
  State<TabsPage> createState() => _TabsPageState();
}

class _TabsPageState extends State<TabsPage> {
  int _tabs = 3;

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      sideMargin: 0,
      children: <Widget>[
        const SectionTitle(
          'Primary',
          topMargin: 16,
          sideMargin: 16,
          titleSmall: true,
        ),
        const _Tabs(
          tabs: <Widget>[
            Tab(text: 'Artists'),
            Tab(text: 'Albums'),
            Tab(text: 'Tracks'),
            Tab(text: 'Playlists'),
          ],
        ),
        const SectionTitle(
          'Secondary',
          topMargin: 16,
          sideMargin: 16,
          titleSmall: true,
        ),
        const _Tabs(
          secondary: true,
          tabs: <Widget>[
            Tab(text: 'All'),
            Tab(text: 'Bookmarked'),
            Tab(text: 'On this device'),
          ],
        ),
        const SectionTitle(
          'Icons',
          topMargin: 16,
          sideMargin: 16,
          titleSmall: true,
        ),
        const _Tabs(
          tabs: <Widget>[
            Tab(icon: Icon(Icons.album, semanticLabel: 'Albums')),
            Tab(icon: Icon(Icons.person, semanticLabel: 'Artists')),
            Tab(icon: Icon(Icons.queue_music, semanticLabel: 'Playlists')),
          ],
        ),
        const SectionTitle(
          'Icons and texts',
          topMargin: 16,
          sideMargin: 16,
          titleSmall: true,
        ),
        const _Tabs(
          tabs: <Widget>[
            Tab(text: 'Albums', icon: Icon(Icons.album)),
            Tab(text: 'Artists', icon: Icon(Icons.person)),
            Tab(text: 'No icon'),
          ],
        ),
        const SectionTitle(
          'Scrollable',
          topMargin: 16,
          sideMargin: 16,
          titleSmall: true,
        ),
        const _Tabs(
          scrollable: true,
          tabs: <Widget>[
            Tab(text: 'Jazz'),
            Tab(text: 'Ambient'),
            Tab(text: 'Folk'),
            Tab(text: 'Electronic'),
            Tab(text: 'Pop'),
            Tab(text: 'Classical'),
            Tab(text: 'Film music'),
            Tab(text: 'Soul'),
            Tab(text: 'Blues'),
            Tab(text: 'Singer-songwriter'),
          ],
        ),
        const SectionTitle(
          'Joins and leaves',
          topMargin: 16,
          sideMargin: 16,
          titleSmall: true,
        ),
        _Tabs(
          tabs: <Widget>[
            for (int i = 0; i < _tabs; ++i) Tab(text: 'Tab ${i + 1}'),
          ],
        ),
        Padding(
          padding: const EdgeInsets.symmetric(horizontal: 16),
          child: Row(
            spacing: 8,
            children: <Widget>[
              OutlinedButton(
                onPressed: _tabs < 6 ? () => setState(() => ++_tabs) : null,
                child: const Text('Add'),
              ),
              OutlinedButton(
                onPressed: _tabs > 1 ? () => setState(() => --_tabs) : null,
                child: const Text('Remove'),
              ),
            ],
          ),
        ),
      ],
    );
  }
}

/// A bar with a controller of its own, and the line that names the chosen tab.
class _Tabs extends StatelessWidget {
  const _Tabs({
    required this.tabs,
    this.secondary = false,
    this.scrollable = false,
  });

  final List<Widget> tabs;
  final bool secondary;
  final bool scrollable;

  @override
  Widget build(BuildContext context) {
    return DefaultTabController(
      length: tabs.length,
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        spacing: 8,
        children: <Widget>[
          if (secondary)
            TabBar.secondary(tabs: tabs, isScrollable: scrollable)
          else
            TabBar(tabs: tabs, isScrollable: scrollable),
          Padding(
            padding: const EdgeInsets.symmetric(horizontal: 16),
            child: Builder(
              builder: (BuildContext context) {
                final TabController controller = DefaultTabController.of(
                  context,
                );
                return ListenableBuilder(
                  listenable: controller,
                  builder: (BuildContext context, Widget? child) => PageText(
                    'Chosen: ${controller.index + 1} of ${tabs.length}',
                  ),
                );
              },
            ),
          ),
        ],
      ),
    );
  }
}
