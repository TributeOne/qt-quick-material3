// The counterpart of examples/gallery/pages/TabBarViewPage.qml.
//
// TabBarView: pages below a TabBar that are swiped, a long list in each. The
// original builds a page as it comes into view; here it stays afterwards
// (AutomaticKeepAliveClientMixin), as the pages of the Qt gallery do.

import 'package:material_ui/material_ui.dart';

class TabBarViewPage extends StatelessWidget {
  const TabBarViewPage({super.key});

  @override
  Widget build(BuildContext context) {
    return const DefaultTabController(
      length: 4,
      child: Column(
        children: <Widget>[
          TabBar(
            tabs: <Widget>[
              Tab(text: 'Artists'),
              Tab(text: 'Albums'),
              Tab(text: 'Tracks'),
              Tab(text: 'Playlists'),
            ],
          ),
          Expanded(
            child: TabBarView(
              children: <Widget>[
                _Rows(kind: 'Artist', icon: Icons.person),
                _Rows(kind: 'Album', icon: Icons.album),
                _Rows(kind: 'Track', icon: Icons.music_note),
                _Rows(kind: 'Playlist', icon: Icons.queue_music),
              ],
            ),
          ),
        ],
      ),
    );
  }
}

class _Rows extends StatefulWidget {
  const _Rows({required this.kind, required this.icon});

  final String kind;
  final IconData icon;

  @override
  State<_Rows> createState() => _RowsState();
}

class _RowsState extends State<_Rows> with AutomaticKeepAliveClientMixin {
  @override
  bool get wantKeepAlive => true;

  @override
  Widget build(BuildContext context) {
    super.build(context);
    return ListView.builder(
      itemCount: 200,
      itemBuilder: (BuildContext context, int index) => ListTile(
        leading: Icon(widget.icon),
        title: Text('${widget.kind} ${index + 1}'),
        subtitle: const Text('Supporting text'),
        onTap: () {},
      ),
    );
  }
}
