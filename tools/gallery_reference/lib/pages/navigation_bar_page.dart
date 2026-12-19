// The counterpart of examples/gallery/pages/NavigationBarPage.qml.
//
// NavigationBar: the three label behaviors, a bar with a disabled destination, and a bar at
// the window's lower edge, which keeps its destinations out of the window's insets. Below each
// bar in a section a line names the chosen destination. The bars in the sections are not at
// that edge: the insets are taken away from around them, which is primary: false on the Qt
// page.
//
// The bar at the edge is the bottomNavigationBar of a Scaffold of its own, whose body is the
// page. Each bar keeps its chosen index in the page's state, as a TabBar of Qt keeps its
// currentIndex.
// The body scrolls under that bar and ends with room for it, its height with
// the inset, as the Qt page's Flickable has it as its bottomMargin.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class NavigationBarPage extends StatefulWidget {
  const NavigationBarPage({super.key});

  @override
  State<NavigationBarPage> createState() => _NavigationBarPageState();
}

class _NavigationBarPageState extends State<NavigationBarPage> {
  final List<int> _chosen = <int>[0, 0, 0, 0];
  int _lower = 0;

  // The bar of a section and the line below it
  List<Widget> _section(
    int section, {
    NavigationDestinationLabelBehavior? labelBehavior,
    bool searchEnabled = true,
  }) => <Widget>[
    MediaQuery.removePadding(
      context: context,
      removeLeft: true,
      removeTop: true,
      removeRight: true,
      removeBottom: true,
      child: NavigationBar(
        selectedIndex: _chosen[section],
        labelBehavior: labelBehavior,
        onDestinationSelected: (int index) =>
            setState(() => _chosen[section] = index),
        destinations: _destinations(searchEnabled: searchEnabled),
      ),
    ),
    Padding(
      padding: const EdgeInsets.only(left: 16),
      child: PageText('Chosen: ${_chosen[section] + 1} of 3'),
    ),
  ];

  static List<Widget> _destinations({bool searchEnabled = true}) => <Widget>[
    const NavigationDestination(
      icon: Icon(Icons.library_music),
      label: 'Songs',
    ),
    NavigationDestination(
      icon: const Icon(Icons.search),
      selectedIcon: const Icon(Icons.manage_search),
      label: 'Search',
      enabled: searchEnabled,
    ),
    const NavigationDestination(icon: Icon(Icons.queue_music), label: 'Queue'),
  ];

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      // The page scrolls under the bar; the Scaffold gives it the bar's height
      // with the inset as its padding at the bottom (scaffold.dart:1064-1066)
      extendBody: true,
      body: Builder(
        builder: (BuildContext context) => PageColumn(
          sideMargin: 0,
          bottomExtra: MediaQuery.paddingOf(context).bottom,
          children: <Widget>[
            const SectionTitle(
              'Labels shown',
              topMargin: 16,
              titleSmall: true,
              sideMargin: 16,
            ),
            ..._section(0),
            const SectionTitle(
              'The chosen label only',
              topMargin: 16,
              titleSmall: true,
              sideMargin: 16,
            ),
            ..._section(
              1,
              labelBehavior:
                  NavigationDestinationLabelBehavior.onlyShowSelected,
            ),
            const SectionTitle(
              'No labels',
              topMargin: 16,
              titleSmall: true,
              sideMargin: 16,
            ),
            ..._section(
              2,
              labelBehavior: NavigationDestinationLabelBehavior.alwaysHide,
            ),
            const SectionTitle(
              'A disabled destination',
              topMargin: 16,
              titleSmall: true,
              sideMargin: 16,
            ),
            ..._section(3, searchEnabled: false),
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
      ),
      bottomNavigationBar: NavigationBar(
        selectedIndex: _lower,
        onDestinationSelected: (int index) => setState(() => _lower = index),
        destinations: _destinations(),
      ),
    );
  }
}
