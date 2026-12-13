// The counterpart of examples/gallery/pages/SimpleDialogPage.qml.
//
// SimpleDialog: one with options, one with a choice of one by radio buttons, and one with
// more rows than the window has room for.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class SimpleDialogPage extends StatefulWidget {
  const SimpleDialogPage({super.key});

  @override
  State<SimpleDialogPage> createState() => _SimpleDialogPageState();
}

class _SimpleDialogPageState extends State<SimpleDialogPage> {
  String _lastResult = 'none';
  String _sorting = 'Name';

  Future<void> _open(Widget dialog, {bool sorts = false}) async {
    final String? result = await showDialog<String>(
      context: context,
      builder: (_) => dialog,
    );
    if (result == null || !mounted) {
      return;
    }
    setState(() {
      _lastResult = result;
      if (sorts) {
        _sorting = result;
      }
    });
  }

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      children: <Widget>[
        const PageText('Each button opens a dialog with rows to choose from.'),
        TextButton(
          onPressed: () => _open(
            const _OptionsDialog('Add to', <String>[
              'Favorites',
              'Night Drive',
              'A list with a name that is long enough to need a second line',
            ]),
          ),
          child: const Text('Options'),
        ),
        TextButton(
          onPressed: () => _open(_RadiosDialog(_sorting), sorts: true),
          child: const Text('Radio buttons'),
        ),
        TextButton(
          onPressed: () => _open(
            _OptionsDialog('Choose a row', <String>[
              for (int i = 1; i <= 30; i++) 'Row $i',
            ]),
          ),
          child: const Text('Thirty rows'),
        ),
        PageText('Last result: $_lastResult'),
      ],
    );
  }
}

class _OptionsDialog extends StatelessWidget {
  const _OptionsDialog(this.title, this.options);

  final String title;
  final List<String> options;

  @override
  Widget build(BuildContext context) => SimpleDialog(
    title: Text(title),
    children: <Widget>[
      for (final String option in options)
        SimpleDialogOption(
          onPressed: () => Navigator.pop(context, option),
          child: Text(option),
        ),
    ],
  );
}

class _RadiosDialog extends StatelessWidget {
  const _RadiosDialog(this.sorting);

  final String sorting;

  @override
  Widget build(BuildContext context) => RadioGroup<String>(
    groupValue: sorting,
    onChanged: (String? value) => Navigator.pop(context, value),
    child: SimpleDialog(
      title: const Text('Sort by'),
      children: <Widget>[
        for (final String value in const <String>['Name', 'Artist', 'Date'])
          RadioListTile<String>(value: value, title: Text(value)),
      ],
    ),
  );
}
