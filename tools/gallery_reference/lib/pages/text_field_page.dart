// The counterpart of examples/gallery/pages/TextFieldPage.qml.
//
// The text field in its three decorations: the default underline, filled and outlined.
// Each with a label and a helper text, one with the error text that the switch at the top
// turns on, one with icons, one with a text before the input, one disabled, and a password
// field. The field without a label shows a hint. The second switch gives the fields the parts of
// a selection that the Qt page's Theme.StyleControls stands for (decisions 0023 and 0024): on
// iOS and macOS the original's own, which a field has anyway: the Cupertino handles and toolbar
// (cupertinoTextSelectionHandleControls, text_field.dart:1629-1641) and the Cupertino desktop
// menu (cupertinoDesktopTextSelectionHandleControls, :1645-1648); elsewhere the Material handles
// (materialTextSelectionHandleControls, text_selection.dart:317-318), with the toolbar or menu the
// platform gets (adaptive_text_selection_toolbar.dart:301-339). Off, a field has its platform's
// (text_field.dart:1618-1702).
//
// The Qt side's TextField is the original's TextField with its InputDecoration laid flat
// on it: filled is InputDecoration.filled, border Underline and Outline are an
// UnderlineInputBorder (the default, input_decorator.dart:2299-2302) and an
// OutlineInputBorder, labelText, helperText, errorText, prefixText and the hint
// (placeholderText) are the decoration's, prefixIcon and suffixIcon are Icons of the names the Qt page gives,
// and the password echo mode is obscureText.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class TextFieldPage extends StatefulWidget {
  const TextFieldPage({super.key});

  @override
  State<TextFieldPage> createState() => _TextFieldPageState();
}

class _TextFieldPageState extends State<TextFieldPage> {
  // The text beside the switch, which is also the switch's name
  static const String _errorSwitchText = 'Show the error';
  static const String _controlsSwitchText = "The style's selection controls";

  bool _showError = false;
  bool _styleControls = false;

  @override
  Widget build(BuildContext context) {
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
        const SectionTitle('Underline (the default)'),
        _Decoration(showError: _showError, styleControls: _styleControls),
        const SectionTitle('Filled', topMargin: 16),
        _Decoration(
          showError: _showError,
          styleControls: _styleControls,
          filled: true,
        ),
        const SectionTitle('Outlined', topMargin: 16),
        _Decoration(
          showError: _showError,
          styleControls: _styleControls,
          outlined: true,
        ),
      ],
    );
  }
}

/// One decoration: a column of fields, 16 apart, that differ in what they show.
class _Decoration extends StatefulWidget {
  const _Decoration({
    required this.showError,
    required this.styleControls,
    this.filled = false,
    this.outlined = false,
  });

  final bool showError;
  final bool styleControls;
  final bool filled;
  final bool outlined;

  @override
  State<_Decoration> createState() => _DecorationState();
}

class _DecorationState extends State<_Decoration> {
  // the text of the disabled field
  final TextEditingController _disabledText = TextEditingController(
    text: 'Input text',
  );

  @override
  void dispose() {
    _disabledText.dispose();
    super.dispose();
  }

  InputDecoration _decoration({
    String? labelText,
    String? helperText,
    String? errorText,
    String? hintText,
    String? prefixText,
    Widget? prefixIcon,
    Widget? suffixIcon,
  }) {
    return InputDecoration(
      filled: widget.filled,
      border: widget.outlined ? const OutlineInputBorder() : null,
      labelText: labelText,
      helperText: helperText,
      errorText: errorText,
      hintText: hintText,
      prefixText: prefixText,
      prefixIcon: prefixIcon,
      suffixIcon: suffixIcon,
    );
  }

  // The style's parts: on iOS and macOS the original's own, elsewhere the Material handles;
  // or the platform's
  TextSelectionControls? get _controls =>
      widget.styleControls && !_cupertino(Theme.of(context).platform)
      ? materialTextSelectionHandleControls
      : null;

  static bool _cupertino(TargetPlatform platform) =>
      platform == TargetPlatform.iOS || platform == TargetPlatform.macOS;

  @override
  Widget build(BuildContext context) {
    return Column(
      spacing: 16,
      children: <Widget>[
        TextField(
          selectionControls: _controls,
          decoration: _decoration(
            labelText: 'Label',
            helperText: 'Supporting text',
          ),
        ),
        TextField(
          selectionControls: _controls,
          decoration: _decoration(
            labelText: 'Label',
            helperText: 'Supporting text',
            errorText: widget.showError ? 'Error text' : null,
          ),
        ),
        TextField(
          selectionControls: _controls,
          decoration: _decoration(
            labelText: 'Label',
            prefixIcon: const Icon(Icons.menu),
            suffixIcon: const Icon(Icons.close),
          ),
        ),
        TextField(
          selectionControls: _controls,
          decoration: _decoration(labelText: 'Label', prefixText: r'$ '),
        ),
        TextField(
          selectionControls: _controls,
          decoration: _decoration(hintText: 'Hint'),
        ),
        TextField(
          selectionControls: _controls,
          obscureText: true,
          decoration: _decoration(labelText: 'Password'),
        ),
        TextField(
          selectionControls: _controls,
          enabled: false,
          controller: _disabledText,
          decoration: _decoration(labelText: 'Label'),
        ),
      ],
    );
  }
}
