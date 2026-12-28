// The counterpart of examples/gallery/pages/NavigationRailPage.qml.
//
// NavigationRail: the three label types, the extended rail, which its menu button extends and
// folds, one with leading and trailing and its destinations in the middle, one with a disabled
// destination and one that scrolls. Beside each rail a line names the chosen destination. The
// rails are not at the window's side: the insets are taken away from around them, which is
// primary: false on the Qt page.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class NavigationRailPage extends StatefulWidget {
  const NavigationRailPage({super.key});

  @override
  State<NavigationRailPage> createState() => _NavigationRailPageState();
}

class _NavigationRailPageState extends State<NavigationRailPage> {
  final List<int> _chosen = <int>[0, 0, 0, 0, 0, 0, 0];
  bool _extended = false;

  // The rail of a section and the line beside it
  Widget _section(
    int section, {
    double height = 220,
    NavigationRailLabelType? labelType,
    bool extended = false,
    bool searchEnabled = true,
    bool scrollable = false,
    double? groupAlignment,
    bool trailingAtBottom = false,
    Widget? leading,
    Widget? trailing,
  }) => Padding(
    padding: const EdgeInsets.only(left: 16),
    child: SizedBox(
      height: height,
      child: Row(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: <Widget>[
          MediaQuery.removePadding(
            context: context,
            removeLeft: true,
            removeTop: true,
            removeRight: true,
            removeBottom: true,
            child: NavigationRail(
              backgroundColor: Theme.of(context).colorScheme.surfaceContainer,
              selectedIndex: _chosen[section],
              labelType: labelType,
              extended: extended,
              scrollable: scrollable,
              groupAlignment: groupAlignment,
              trailingAtBottom: trailingAtBottom,
              leading: leading,
              trailing: trailing,
              onDestinationSelected: (int index) =>
                  setState(() => _chosen[section] = index),
              destinations: <NavigationRailDestination>[
                const NavigationRailDestination(
                  icon: Icon(Icons.library_music),
                  label: Text('Songs'),
                ),
                NavigationRailDestination(
                  icon: const Icon(Icons.search),
                  selectedIcon: const Icon(Icons.manage_search),
                  label: const Text('Search'),
                  disabled: !searchEnabled,
                ),
                const NavigationRailDestination(
                  icon: Icon(Icons.queue_music),
                  label: Text('Queue'),
                ),
              ],
            ),
          ),
          const SizedBox(width: 16),
          PageText('${_chosen[section] + 1} of 3'),
        ],
      ),
    ),
  );

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      sideMargin: 0,
      children: <Widget>[
        const SectionTitle(
          'No labels',
          topMargin: 16,
          titleSmall: true,
          sideMargin: 16,
        ),
        _section(0, height: 160),
        const SectionTitle(
          'The chosen label only',
          topMargin: 16,
          titleSmall: true,
          sideMargin: 16,
        ),
        _section(1, labelType: NavigationRailLabelType.selected),
        const SectionTitle(
          'Labels shown',
          topMargin: 16,
          titleSmall: true,
          sideMargin: 16,
        ),
        _section(2, labelType: NavigationRailLabelType.all),
        const SectionTitle(
          'Extended by its button',
          topMargin: 16,
          titleSmall: true,
          sideMargin: 16,
        ),
        _section(
          3,
          extended: _extended,
          leading: IconButton(
            icon: const Icon(Icons.menu),
            tooltip: 'Menu',
            onPressed: () => setState(() => _extended = !_extended),
          ),
        ),
        const SectionTitle(
          'Leading and trailing',
          topMargin: 16,
          titleSmall: true,
          sideMargin: 16,
        ),
        _section(
          4,
          height: 340,
          groupAlignment: 0,
          trailingAtBottom: true,
          leading: FloatingActionButton(
            heroTag: null,
            tooltip: 'Add',
            onPressed: () {},
            child: const Icon(Icons.add),
          ),
          trailing: IconButton(
            icon: const Icon(Icons.settings),
            tooltip: 'Settings',
            onPressed: () {},
          ),
        ),
        const SectionTitle(
          'A disabled destination',
          topMargin: 16,
          titleSmall: true,
          sideMargin: 16,
        ),
        _section(
          5,
          labelType: NavigationRailLabelType.all,
          searchEnabled: false,
        ),
        const SectionTitle(
          'A rail that scrolls',
          topMargin: 16,
          titleSmall: true,
          sideMargin: 16,
        ),
        _section(6, height: 120, scrollable: true),
      ],
    );
  }
}
