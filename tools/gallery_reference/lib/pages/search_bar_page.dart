// The counterpart of examples/gallery/pages/SearchBarPage.qml.
//
// SearchBar: with a hint, whose search the line below it shows; with a search icon before the
// text and two buttons after it, the first of which clears the text; and disabled. The keyboard's
// enter key of the first two says Search. A tap anywhere on a bar but on its buttons gives it the
// focus.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class SearchBarPage extends StatefulWidget {
  const SearchBarPage({super.key});

  @override
  State<SearchBarPage> createState() => _SearchBarPageState();
}

class _SearchBarPageState extends State<SearchBarPage> {
  final TextEditingController _iconsController = TextEditingController();
  String _searched = '';

  @override
  void dispose() {
    _iconsController.dispose();
    super.dispose();
  }

  void _search(String text) => setState(() => _searched = text);

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      children: <Widget>[
        const SectionTitle('With a hint', topMargin: 0, titleSmall: true),
        SearchBar(
          hintText: 'Search',
          textInputAction: TextInputAction.search,
          onSubmitted: _search,
        ),
        PageText('Searched: $_searched'),
        const SectionTitle(
          'With leading and trailing',
          topMargin: 16,
          titleSmall: true,
        ),
        SearchBar(
          controller: _iconsController,
          hintText: 'Search',
          textInputAction: TextInputAction.search,
          onSubmitted: _search,
          leading: const Icon(Icons.search),
          trailing: <Widget>[
            IconButton(
              tooltip: 'Clear',
              icon: const Icon(Icons.close),
              onPressed: _iconsController.clear,
            ),
            IconButton(
              tooltip: 'More',
              icon: const Icon(Icons.more_vert),
              onPressed: () {},
            ),
          ],
        ),
        const SectionTitle('Disabled', topMargin: 16, titleSmall: true),
        const SearchBar(
          enabled: false,
          hintText: 'Search',
          leading: Icon(Icons.search),
        ),
      ],
    );
  }
}
