// The counterpart of examples/gallery/pages/SearchAnchorPage.qml.
//
// SearchAnchor: a bar whose view suggests fruits by what is typed, a choice of the form of its
// view, full screen or docked; and an icon button that opens a view whose suggestions come half a
// second later. The line below each shows what was chosen or searched.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

const List<String> _fruits = <String>[
  'Apple',
  'Apricot',
  'Banana',
  'Blackberry',
  'Blueberry',
  'Cherry',
  'Fig',
  'Grape',
  'Kiwi',
  'Lemon',
  'Mango',
  'Melon',
  'Orange',
  'Peach',
  'Pear',
  'Pineapple',
  'Plum',
  'Raspberry',
  'Strawberry',
];

Iterable<String> _find(String text) => _fruits.where(
  (String fruit) => fruit.toLowerCase().contains(text.toLowerCase()),
);

class SearchAnchorPage extends StatefulWidget {
  const SearchAnchorPage({super.key});

  @override
  State<SearchAnchorPage> createState() => _SearchAnchorPageState();
}

class _SearchAnchorPageState extends State<SearchAnchorPage> {
  final SearchController _bar = SearchController();
  final SearchController _icon = SearchController();
  bool _fullScreen = false;
  String _chosen = '';
  String _chosenLater = '';

  @override
  void dispose() {
    _bar.dispose();
    _icon.dispose();
    super.dispose();
  }

  Iterable<Widget> _tiles(SearchController controller, String text) =>
      _find(text).map(
        (String fruit) => ListTile(
          title: Text(fruit),
          onTap: () => controller.closeView(fruit),
        ),
      );

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      children: <Widget>[
        const SectionTitle('With a search bar', topMargin: 0, titleSmall: true),
        SearchAnchor.bar(
          searchController: _bar,
          isFullScreen: _fullScreen,
          barHintText: 'Search fruits',
          textInputAction: TextInputAction.search,
          suggestionsBuilder: (
            BuildContext context,
            SearchController controller,
          ) => _tiles(controller, controller.text),
          onSubmitted: (_) => _bar.closeView(null),
          onClose: () => setState(() => _chosen = _bar.text),
        ),
        PageText('Search: $_chosen'),
        SwitchListTile(
          title: const Text('Full screen'),
          value: _fullScreen,
          onChanged: (bool value) => setState(() => _fullScreen = value),
        ),
        const SectionTitle(
          'With an icon button, suggestions that come later',
          topMargin: 16,
          titleSmall: true,
        ),
        SearchAnchor(
          searchController: _icon,
          isFullScreen: _fullScreen,
          viewHintText: 'Search fruits',
          textInputAction: TextInputAction.search,
          builder: (BuildContext context, SearchController controller) =>
              IconButton(
                tooltip: 'Search',
                icon: const Icon(Icons.search),
                onPressed: controller.openView,
              ),
          suggestionsBuilder:
              (BuildContext context, SearchController controller) async {
                final String text = controller.text;
                await Future<void>.delayed(const Duration(milliseconds: 500));
                return _tiles(controller, text);
              },
          viewOnSubmitted: (_) => _icon.closeView(null),
          viewOnClose: () => setState(() => _chosenLater = _icon.text),
        ),
        PageText('Search: $_chosenLater'),
      ],
    );
  }
}
