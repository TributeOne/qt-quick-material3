// The counterpart of examples/gallery/pages/CheckboxPage.qml.
//
// Checkbox and CheckboxListTile. States: unchecked, checked, partially checked, disabled
// and with an error, each with a text beside it. Interactive: one check box that toggles
// and a tristate one that goes through its three values. List tiles with the check box at
// the end, which a switch disables as while saving; one with the check box at the start
// and no content padding, in a box as narrow as a dialog; one with a subtitle.
//
// The boxes of "States" take taps as the Qt page's do: an enabled one changes its value,
// a tristate one goes through its three. A tristate box goes unchecked, checked,
// partially checked (flutter: widgets/toggleable.dart:237-250), the order the Qt style's
// CheckBox ports. The default affinity is ListTileControlAffinity.platform, which puts the
// box at the trailing edge on every platform (checkbox_list_tile.dart:597-601). The text
// beside a box or the switch is the Qt page's PageText; it is the control's name for
// assistive technology there, here the control's semantics label.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class CheckboxPage extends StatefulWidget {
  const CheckboxPage({super.key});

  @override
  State<CheckboxPage> createState() => _CheckboxPageState();
}

class _CheckboxPageState extends State<CheckboxPage> {
  // the values of the enabled boxes of "States"
  bool _unchecked = false;
  bool _checked = true;
  bool? _partial;
  bool _errorUnchecked = false;
  bool _errorChecked = true;

  bool _toggled = false;
  bool? _cycled = false;
  final Set<String> _people = <String>{'Bob'};
  bool _saving = false;
  bool _dontAskAgain = false;
  bool _downloads = true;

  static String _name(bool? value) => switch (value) {
    false => 'Unchecked',
    true => 'Checked',
    null => 'Partially checked',
  };

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      spacing: 0,
      children: <Widget>[
        const SectionTitle('States', topMargin: 0, titleSmall: true),
        _Labeled(
          label: 'Unchecked',
          value: _unchecked,
          onChanged: (bool? value) => setState(() => _unchecked = value!),
        ),
        _Labeled(
          label: 'Checked',
          value: _checked,
          onChanged: (bool? value) => setState(() => _checked = value!),
        ),
        _Labeled(
          label: 'Partially checked',
          value: _partial,
          tristate: true,
          onChanged: (bool? value) => setState(() => _partial = value),
        ),
        const _Labeled(label: 'Disabled, unchecked', value: false),
        const _Labeled(label: 'Disabled, checked', value: true),
        _Labeled(
          label: 'Error, unchecked',
          value: _errorUnchecked,
          isError: true,
          onChanged: (bool? value) => setState(() => _errorUnchecked = value!),
        ),
        _Labeled(
          label: 'Error, checked',
          value: _errorChecked,
          isError: true,
          onChanged: (bool? value) => setState(() => _errorChecked = value!),
        ),
        const SectionTitle('Interactive', topMargin: 16, titleSmall: true),
        _Labeled(
          label: _name(_toggled),
          value: _toggled,
          onChanged: (bool? value) => setState(() => _toggled = value!),
        ),
        _Labeled(
          label: _name(_cycled),
          value: _cycled,
          tristate: true,
          onChanged: (bool? value) => setState(() => _cycled = value),
        ),
        const SectionTitle(
          'List tile, trailing',
          topMargin: 16,
          titleSmall: true,
        ),
        for (final String person in const <String>['Alice', 'Bob', 'Carol'])
          CheckboxListTile(
            title: Text(person),
            value: _people.contains(person),
            onChanged: _saving
                ? null
                : (bool? value) => setState(() {
                    if (value!) {
                      _people.add(person);
                    } else {
                      _people.remove(person);
                    }
                  }),
          ),
        // The switch draws no label: the text beside it
        Row(
          spacing: 16,
          children: <Widget>[
            Semantics(
              label: _savingText,
              child: Switch(
                value: _saving,
                onChanged: (bool value) => setState(() => _saving = value),
              ),
            ),
            const Expanded(
              child: ExcludeSemantics(child: PageText(_savingText)),
            ),
          ],
        ),
        const SectionTitle(
          'List tile, leading',
          topMargin: 16,
          titleSmall: true,
        ),
        // As wide as a dialog's content
        SizedBox(
          width: 280,
          child: CheckboxListTile(
            title: const Text("Don't ask again"),
            controlAffinity: ListTileControlAffinity.leading,
            // the app's contentPadding of zero
            contentPadding: EdgeInsets.zero,
            value: _dontAskAgain,
            onChanged: (bool? value) => setState(() => _dontAskAgain = value!),
          ),
        ),
        const SectionTitle(
          'List tile with subtitle',
          topMargin: 16,
          titleSmall: true,
        ),
        CheckboxListTile(
          title: const Text('Downloads'),
          subtitle: const Text('Keep on this device'),
          value: _downloads,
          onChanged: (bool? value) => setState(() => _downloads = value!),
        ),
      ],
    );
  }

  // The switch's text, a value as on the Qt page (the switch's text, shown beside it)
  static const String _savingText = 'Saving';
}

/// A check box with its text beside it, 8 apart. The text names the box for
/// assistive technology. Without [onChanged] the box is disabled.
class _Labeled extends StatelessWidget {
  const _Labeled({
    required this.label,
    required this.value,
    this.onChanged,
    this.tristate = false,
    this.isError = false,
  });

  final String label;
  final bool? value;
  final ValueChanged<bool?>? onChanged;
  final bool tristate;
  final bool isError;

  @override
  Widget build(BuildContext context) {
    return Row(
      spacing: 8,
      children: <Widget>[
        Semantics(
          label: label,
          child: Checkbox(
            value: value,
            tristate: tristate,
            isError: isError,
            onChanged: onChanged,
          ),
        ),
        Expanded(child: ExcludeSemantics(child: PageText(label))),
      ],
    );
  }
}
