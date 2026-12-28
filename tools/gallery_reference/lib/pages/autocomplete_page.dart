// The counterpart of examples/gallery/pages/AutocompletePage.qml.
//
// Autocomplete: the plain field, with the option that was selected in the line below it; options
// that are more than their text, found by the address too; options that come a moment later; and a
// list that opens to the side with more room.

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
  'Orange',
  'Peach',
  'Pear',
  'Plum',
];

typedef _Person = ({String name, String mail});

const List<_Person> _people = <_Person>[
  (name: 'Alice', mail: 'alice@example.com'),
  (name: 'Bob', mail: 'bob@example.com'),
  (name: 'Charlie', mail: 'charlie@example.org'),
];

Iterable<String> _find(String text) => _fruits.where(
  (String fruit) => fruit.toLowerCase().contains(text.toLowerCase()),
);

/// A field with a label, in place of the one without.
AutocompleteFieldViewBuilder _labelled(String label) =>
    (
      BuildContext context,
      TextEditingController controller,
      FocusNode focusNode,
      VoidCallback onFieldSubmitted,
    ) => TextField(
      controller: controller,
      focusNode: focusNode,
      decoration: InputDecoration(labelText: label),
      onSubmitted: (String text) => onFieldSubmitted(),
    );

class AutocompletePage extends StatefulWidget {
  const AutocompletePage({super.key});

  @override
  State<AutocompletePage> createState() => _AutocompletePageState();
}

class _AutocompletePageState extends State<AutocompletePage> {
  String _fruit = '';

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      children: <Widget>[
        const SectionTitle('A plain field', topMargin: 0, titleSmall: true),
        Autocomplete<String>(
          optionsBuilder: (TextEditingValue value) =>
              value.text.isEmpty ? const <String>[] : _find(value.text),
          onSelected: (String option) => setState(() => _fruit = option),
        ),
        PageText('Selected: $_fruit'),
        const SectionTitle(
          'Found by the name or the address',
          topMargin: 16,
          titleSmall: true,
        ),
        Autocomplete<_Person>(
          displayStringForOption: (_Person person) => person.name,
          optionsBuilder: (TextEditingValue value) => _people.where(
            (_Person person) => '${person.name} ${person.mail}'
                .toLowerCase()
                .contains(value.text.toLowerCase()),
          ),
          fieldViewBuilder: _labelled('Person'),
        ),
        const SectionTitle(
          'Options that come later',
          topMargin: 16,
          titleSmall: true,
        ),
        Autocomplete<String>(
          optionsBuilder: (TextEditingValue value) =>
              Future<Iterable<String>>.delayed(
                const Duration(seconds: 1),
                () => _find(value.text),
              ),
          fieldViewBuilder: _labelled('Fruit'),
        ),
        const SectionTitle(
          'Opens where there is more room',
          topMargin: 16,
          titleSmall: true,
        ),
        Autocomplete<String>(
          optionsBuilder: (TextEditingValue value) => _find(value.text),
          optionsViewOpenDirection: OptionsViewOpenDirection.mostSpace,
          fieldViewBuilder: _labelled('Fruit'),
        ),
      ],
    );
  }
}
