// SPDX-License-Identifier: BSD-3-Clause

// The counterpart of examples/gallery/pages/DrawerPage.qml.
//
// Drawer: one at the start, one at the end, and one that a tap beside does not close. Each
// section's button opens what its title says.
//
// The page is a Scaffold of its own with the drawers, so they and their scrim lie over the page
// and not over the app bar, where the Qt page's cover the window. A Scaffold has one drawer at
// the start: the one that stays takes the first one's place, with drawerBarrierDismissible
// false and drawerEnableOpenDragGesture false, before it is opened.

import 'package:flutter/scheduler.dart';
import 'package:material_ui/material_ui.dart';

import '../section.dart';

class DrawerPage extends StatefulWidget {
  const DrawerPage({super.key});

  @override
  State<DrawerPage> createState() => _DrawerPageState();
}

class _DrawerPageState extends State<DrawerPage> {
  final GlobalKey<ScaffoldState> _scaffold = GlobalKey<ScaffoldState>();
  String _lastChoice = 'none';
  bool _staying = false;

  void _open({required bool staying}) {
    setState(() => _staying = staying);
    SchedulerBinding.instance.addPostFrameCallback(
      (_) => _scaffold.currentState?.openDrawer(),
    );
  }

  Widget _drawer() => Drawer(
    child: Builder(
      builder: (BuildContext context) => ListView(
        children: <Widget>[
          for (final (String title, IconData icon) in <(String, IconData)>[
            ('Songs', Icons.library_music),
            ('Albums', Icons.album),
            ('Artists', Icons.person),
          ])
            ListTile(
              leading: Icon(icon),
              title: Text(title),
              onTap: () {
                setState(() => _lastChoice = title);
                Navigator.pop(context);
              },
            ),
        ],
      ),
    ),
  );

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      key: _scaffold,
      drawer: _drawer(),
      endDrawer: _drawer(),
      drawerBarrierDismissible: !_staying,
      drawerEnableOpenDragGesture: !_staying,
      onDrawerChanged: (bool isOpen) {
        if (!isOpen && _staying) {
          setState(() => _staying = false);
        }
      },
      body: PageColumn(
        children: <Widget>[
          const SectionTitle('At the start', topMargin: 16, titleSmall: true),
          TextButton(
            onPressed: () => _open(staying: false),
            child: const Text('Open the drawer'),
          ),
          const SectionTitle('At the end', topMargin: 16, titleSmall: true),
          TextButton(
            onPressed: () => _scaffold.currentState?.openEndDrawer(),
            child: const Text('Open the end drawer'),
          ),
          const SectionTitle(
            'Not closed by a tap beside it',
            topMargin: 16,
            titleSmall: true,
          ),
          TextButton(
            onPressed: () => _open(staying: true),
            child: const Text('Open the drawer that stays'),
          ),
          PageText('Last choice: $_lastChoice'),
        ],
      ),
    );
  }
}
