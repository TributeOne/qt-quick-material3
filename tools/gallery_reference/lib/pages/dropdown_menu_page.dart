// The counterpart of examples/gallery/pages/DropdownMenuPage.qml.
//
// DropdownMenu: a choice, with what was chosen in the line below it; icons and a disabled entry; one
// that filters its entries by what is typed; one that is only chosen from; one that stays open; the
// filled field with an error; and one that is disabled.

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

const List<DropdownMenuEntry<String>> _sizes = <DropdownMenuEntry<String>>[
  DropdownMenuEntry<String>(value: 'small', label: 'Small'),
  DropdownMenuEntry<String>(value: 'medium', label: 'Medium'),
  DropdownMenuEntry<String>(value: 'large', label: 'Large'),
];

class DropdownMenuPage extends StatefulWidget {
  const DropdownMenuPage({super.key});

  @override
  State<DropdownMenuPage> createState() => _DropdownMenuPageState();
}

class _DropdownMenuPageState extends State<DropdownMenuPage> {
  String _color = 'blue';

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      children: <Widget>[
        const SectionTitle('A choice', topMargin: 0, titleSmall: true),
        DropdownMenu<String>(
          label: const Text('Color'),
          initialSelection: 'blue',
          onSelected: (String? value) => setState(() => _color = value ?? ''),
          dropdownMenuEntries: const <DropdownMenuEntry<String>>[
            DropdownMenuEntry<String>(value: 'blue', label: 'Blue'),
            DropdownMenuEntry<String>(value: 'pink', label: 'Pink'),
            DropdownMenuEntry<String>(value: 'green', label: 'Green'),
          ],
        ),
        PageText('Selected: $_color'),
        const SectionTitle('With icons', topMargin: 16, titleSmall: true),
        const DropdownMenu<String>(
          label: Text('Action'),
          leadingIcon: Icon(Icons.search),
          dropdownMenuEntries: <DropdownMenuEntry<String>>[
            DropdownMenuEntry<String>(
              value: 'rename',
              label: 'Rename',
              leadingIcon: Icon(Icons.edit),
            ),
            DropdownMenuEntry<String>(value: 'duplicate', label: 'Duplicate'),
            DropdownMenuEntry<String>(
              value: 'remove',
              label: 'Remove',
              trailingIcon: Icon(Icons.delete),
              enabled: false,
            ),
          ],
        ),
        const SectionTitle(
          'Filtered by what is typed',
          topMargin: 16,
          titleSmall: true,
        ),
        DropdownMenu<String>(
          label: const Text('Fruit'),
          expandedInsets: EdgeInsets.zero,
          enableFilter: true,
          requestFocusOnTap: true,
          menuHeight: 250,
          dropdownMenuEntries: <DropdownMenuEntry<String>>[
            for (final String fruit in _fruits)
              DropdownMenuEntry<String>(value: fruit, label: fruit),
          ],
        ),
        const SectionTitle(
          'Only to choose from',
          topMargin: 16,
          titleSmall: true,
        ),
        const DropdownMenu<String>(
          label: Text('Size'),
          selectOnly: true,
          dropdownMenuEntries: _sizes,
        ),
        const SectionTitle('Stays open', topMargin: 16, titleSmall: true),
        const DropdownMenu<String>(
          label: Text('Size'),
          closeBehavior: DropdownMenuCloseBehavior.none,
          dropdownMenuEntries: _sizes,
        ),
        const SectionTitle(
          'A filled field with an error',
          topMargin: 16,
          titleSmall: true,
        ),
        const DropdownMenu<String>(
          label: Text('Size'),
          errorText: 'Choose one',
          inputDecorationTheme: InputDecorationThemeData(filled: true),
          dropdownMenuEntries: _sizes,
        ),
        const SectionTitle('Disabled', topMargin: 16, titleSmall: true),
        const DropdownMenu<String>(
          label: Text('Size'),
          enabled: false,
          initialSelection: 'medium',
          dropdownMenuEntries: _sizes,
        ),
      ],
    );
  }
}
