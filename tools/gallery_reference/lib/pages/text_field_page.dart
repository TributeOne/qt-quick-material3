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
// (text_field.dart:1618-1702). The third switch, which the Qt page's Theme.selectionLook stands
// for, gives them the Material parts on every platform: the Material handles, the Material
// toolbar or desktop menu and the Material magnifier, where the gestures stay the platform's.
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
  static const String _lookSwitchText = 'Material look';

  bool _showError = false;
  bool _styleControls = false;
  bool _materialLook = false;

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
        Row(
          spacing: 16,
          children: <Widget>[
            Semantics(
              label: _lookSwitchText,
              // only the style's controls have a look to choose
              child: Switch(
                value: _materialLook,
                onChanged: _styleControls
                    ? (bool value) => setState(() => _materialLook = value)
                    : null,
              ),
            ),
            const Expanded(
              child: ExcludeSemantics(child: PageText(_lookSwitchText)),
            ),
          ],
        ),
        const SectionTitle('Underline (the default)'),
        _Decoration(
          showError: _showError,
          styleControls: _styleControls,
          materialLook: _materialLook,
        ),
        const SectionTitle('Filled', topMargin: 16),
        _Decoration(
          showError: _showError,
          styleControls: _styleControls,
          materialLook: _materialLook,
          filled: true,
        ),
        const SectionTitle('Outlined', topMargin: 16),
        _Decoration(
          showError: _showError,
          styleControls: _styleControls,
          materialLook: _materialLook,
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
    required this.materialLook,
    this.filled = false,
    this.outlined = false,
  });

  final bool showError;
  final bool styleControls;
  final bool materialLook;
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
  TextSelectionControls? get _controls {
    final TargetPlatform platform = Theme.of(context).platform;
    if (!widget.styleControls) {
      return null;
    }
    if (_materialLook) {
      return platform == TargetPlatform.macOS
          ? desktopTextSelectionHandleControls
          : materialTextSelectionHandleControls;
    }
    return _cupertino(platform) ? null : materialTextSelectionHandleControls;
  }

  // The Material parts on every platform (the Qt page's Theme.selectionLook)
  bool get _materialLook => widget.styleControls && widget.materialLook;

  // The Material toolbar, or the Material desktop menu where a pointer has a menu, with the
  // buttons the platform's field offers: the adaptive toolbar of Android for iOS's, of Linux for
  // macOS's; the other platforms' are the Material ones already
  Widget _contextMenu(
    BuildContext context,
    EditableTextState editableTextState,
  ) {
    final ThemeData theme = Theme.of(context);
    final Widget toolbar = AdaptiveTextSelectionToolbar.editableText(
      editableTextState: editableTextState,
    );
    if (!_materialLook) {
      return toolbar;
    }
    return Theme(
      data: theme.copyWith(
        platform: switch (theme.platform) {
          TargetPlatform.iOS => TargetPlatform.android,
          TargetPlatform.macOS => TargetPlatform.linux,
          final TargetPlatform other => other,
        },
      ),
      child: toolbar,
    );
  }

  // The Material magnifier where the platform has one (Android and iOS)
  TextMagnifierConfiguration? get _magnifier => _materialLook
      ? TextMagnifierConfiguration(
          magnifierBuilder:
              (
                BuildContext context,
                MagnifierController controller,
                ValueNotifier<MagnifierInfo> magnifierInfo,
              ) {
                return switch (Theme.of(context).platform) {
                  TargetPlatform.android || TargetPlatform.iOS => TextMagnifier(
                    magnifierInfo: magnifierInfo,
                  ),
                  _ => null,
                };
              },
        )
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
          contextMenuBuilder: _contextMenu,
          magnifierConfiguration: _magnifier,
          decoration: _decoration(
            labelText: 'Label',
            helperText: 'Supporting text',
          ),
        ),
        TextField(
          selectionControls: _controls,
          contextMenuBuilder: _contextMenu,
          magnifierConfiguration: _magnifier,
          decoration: _decoration(
            labelText: 'Label',
            helperText: 'Supporting text',
            errorText: widget.showError ? 'Error text' : null,
          ),
        ),
        TextField(
          selectionControls: _controls,
          contextMenuBuilder: _contextMenu,
          magnifierConfiguration: _magnifier,
          decoration: _decoration(
            labelText: 'Label',
            prefixIcon: const Icon(Icons.menu),
            suffixIcon: const Icon(Icons.close),
          ),
        ),
        TextField(
          selectionControls: _controls,
          contextMenuBuilder: _contextMenu,
          magnifierConfiguration: _magnifier,
          decoration: _decoration(labelText: 'Label', prefixText: r'$ '),
        ),
        TextField(
          selectionControls: _controls,
          contextMenuBuilder: _contextMenu,
          magnifierConfiguration: _magnifier,
          decoration: _decoration(hintText: 'Hint'),
        ),
        TextField(
          selectionControls: _controls,
          contextMenuBuilder: _contextMenu,
          magnifierConfiguration: _magnifier,
          obscureText: true,
          decoration: _decoration(labelText: 'Password'),
        ),
        TextField(
          selectionControls: _controls,
          contextMenuBuilder: _contextMenu,
          magnifierConfiguration: _magnifier,
          enabled: false,
          controller: _disabledText,
          decoration: _decoration(labelText: 'Label'),
        ),
      ],
    );
  }
}
