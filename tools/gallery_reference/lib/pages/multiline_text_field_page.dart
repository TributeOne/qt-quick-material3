// The counterpart of examples/gallery/pages/MultilineTextFieldPage.qml.
//
// Text fields of several lines: two that grow with their text up to four lines and then
// scroll it, with an underline and filled, and an outlined one that has a height of its own,
// with a hint and the error text that the switch at the top turns on. The second switch gives the
// fields the parts of a selection that the Qt page's Theme.StyleControls stands for, as on the
// Text Field page.
//
// The Qt side's MultilineTextField is the original's TextField with minLines and maxLines;
// a height of its own is expands in a SizedBox, with the text at the top.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class MultilineTextFieldPage extends StatefulWidget {
  const MultilineTextFieldPage({super.key});

  @override
  State<MultilineTextFieldPage> createState() => _MultilineTextFieldPageState();
}

class _MultilineTextFieldPageState extends State<MultilineTextFieldPage> {
  // The text beside the switch, which is also the switch's name
  static const String _errorSwitchText = 'Show the error';
  static const String _controlsSwitchText = "The style's selection controls";

  final TextEditingController _filledText = TextEditingController(
    text:
        'Input text that goes on until the line is full, and then on the next '
        'one',
  );
  final TextEditingController _longText = TextEditingController(
    text: List<String>.generate(12, (int i) => 'Line ${i + 1}').join('\n'),
  );
  bool _showError = false;
  bool _styleControls = false;

  @override
  void dispose() {
    _filledText.dispose();
    _longText.dispose();
    super.dispose();
  }

  // The style's parts: on iOS and macOS the original's own, elsewhere the Material handles;
  // or the platform's (see text_field_page.dart)
  TextSelectionControls? get _controls =>
      _styleControls &&
          Theme.of(context).platform != TargetPlatform.iOS &&
          Theme.of(context).platform != TargetPlatform.macOS
      ? materialTextSelectionHandleControls
      : null;

  @override
  Widget build(BuildContext context) {
    final String? errorText = _showError ? 'Error text' : null;
    return PageColumn(
      children: <Widget>[
        // The switch draws no label: the text beside it
        Row(
          spacing: 16,
          children: <Widget>[
            Semantics(
              label: _errorSwitchText,
              child: Switch(
                value: _showError,
                onChanged: (bool value) => setState(() => _showError = value),
              ),
            ),
            const Expanded(
              child: ExcludeSemantics(child: PageText(_errorSwitchText)),
            ),
          ],
        ),
        Row(
          spacing: 16,
          children: <Widget>[
            Semantics(
              label: _controlsSwitchText,
              child: Switch(
                value: _styleControls,
                onChanged: (bool value) =>
                    setState(() => _styleControls = value),
              ),
            ),
            const Expanded(
              child: ExcludeSemantics(child: PageText(_controlsSwitchText)),
            ),
          ],
        ),
        const SectionTitle('Up to four lines'),
        TextField(
          selectionControls: _controls,
          minLines: 1,
          maxLines: 4,
          decoration: InputDecoration(
            labelText: 'Label',
            helperText: 'Supporting text',
            errorText: errorText,
          ),
        ),
        Padding(
          padding: const EdgeInsets.only(top: 8),
          child: TextField(
            selectionControls: _controls,
            controller: _filledText,
            minLines: 1,
            maxLines: 4,
            decoration: const InputDecoration(filled: true, labelText: 'Label'),
          ),
        ),
        const SectionTitle('With a height of its own', topMargin: 16),
        SizedBox(
          height: 200,
          child: TextField(
            selectionControls: _controls,
            controller: _longText,
            expands: true,
            maxLines: null,
            textAlignVertical: TextAlignVertical.top,
            decoration: InputDecoration(
              border: const OutlineInputBorder(),
              hintText: 'One thought per line',
              errorText: errorText,
            ),
          ),
        ),
      ],
    );
  }
}
