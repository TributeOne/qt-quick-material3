// SPDX-License-Identifier: BSD-3-Clause

// The counterpart of examples/gallery/pages/NavigationDrawerPage.qml.
//
// NavigationDrawer: one with a headline, destinations of which one is disabled and a divider,
// and one with a header, a footer and more destinations than there is room for. A line names the
// chosen destination of each.
//
// The page is a Scaffold of its own with the drawer, so it lies over the page and not over the
// app bar, where the Qt page's covers the window. A Scaffold has one drawer at the start: the
// long one takes the place of the first, without its drag from the edge, before it is opened.

import 'package:flutter/scheduler.dart';
import 'package:material_ui/material_ui.dart';

import '../section.dart';

class NavigationDrawerPage extends StatefulWidget {
  const NavigationDrawerPage({super.key});

  @override
  State<NavigationDrawerPage> createState() => _NavigationDrawerPageState();
}

class _NavigationDrawerPageState extends State<NavigationDrawerPage> {
  final GlobalKey<ScaffoldState> _scaffold = GlobalKey<ScaffoldState>();
  int _chosen = 0;
  int _longChosen = 0;
  bool _long = false;

  void _open({required bool long}) {
    setState(() => _long = long);
    SchedulerBinding.instance.addPostFrameCallback(
      (_) => _scaffold.currentState?.openDrawer(),
    );
  }

  Widget _headline(String text) => Padding(
    padding: const EdgeInsets.fromLTRB(28, 16, 16, 10),
    child: Align(
      alignment: AlignmentDirectional.centerStart,
      child: Text(text, style: Theme.of(context).textTheme.titleSmall),
    ),
  );

  Widget _menu() => NavigationDrawer(
    selectedIndex: _chosen,
    onDestinationSelected: (int index) => setState(() => _chosen = index),
    children: <Widget>[
      _headline('Library'),
      const NavigationDrawerDestination(
        icon: Icon(Icons.library_music),
        label: Text('Songs'),
      ),
      const NavigationDrawerDestination(
        icon: Icon(Icons.search),
        selectedIcon: Icon(Icons.manage_search),
        label: Text('Search'),
      ),
      const NavigationDrawerDestination(
        icon: Icon(Icons.queue_music),
        label: Text('Queue'),
        enabled: false,
      ),
      const Divider(indent: 28, endIndent: 28),
      const NavigationDrawerDestination(
        icon: Icon(Icons.settings),
        label: Text('Settings'),
      ),
    ],
  );

  Widget _longMenu() => NavigationDrawer(
    selectedIndex: _longChosen,
    onDestinationSelected: (int index) {
      setState(() => _longChosen = index);
      _scaffold.currentState?.closeDrawer();
    },
    header: _headline('Playlists'),
    footer: TextButton(
      onPressed: () => _scaffold.currentState?.closeDrawer(),
      child: const Text('Close'),
    ),
    children: <Widget>[
      for (int i = 1; i <= 20; ++i)
        NavigationDrawerDestination(
          icon: const Icon(Icons.queue_music),
          label: Text('Playlist $i'),
        ),
    ],
  );

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      key: _scaffold,
      drawer: _long ? _longMenu() : _menu(),
      drawerEnableOpenDragGesture: !_long,
      onDrawerChanged: (bool isOpen) {
        if (!isOpen && _long) {
          setState(() => _long = false);
        }
      },
      body: PageColumn(
        children: <Widget>[
          const SectionTitle('Destinations', topMargin: 16, titleSmall: true),
          TextButton(
            onPressed: () => _open(long: false),
            child: const Text('Open the menu'),
          ),
          PageText('Chosen: ${_chosen + 1} of 4'),
          const SectionTitle(
            'Header, footer and a long list',
            topMargin: 16,
            titleSmall: true,
          ),
          TextButton(
            onPressed: () => _open(long: true),
            child: const Text('Open the long menu'),
          ),
          PageText('Chosen: ${_longChosen + 1} of 20'),
        ],
      ),
    );
  }
}
