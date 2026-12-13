// The counterpart of examples/gallery/pages/RadioPage.qml.
//
// Radio and RadioListTile. States: off, on and disabled, each with a text beside it. A
// group of three radio buttons over three rows; list tiles with the radio button at the start,
// one with a subtitle, and one with it at the end and an icon before it. Last, tiles of which
// the app's model chooses one: a second after the tap, or not at all while a switch refuses.
//
// Each radio button of "States" is a RadioGroup of its own, as the Qt page's are alone in their
// rows. The text beside a radio button is the Qt page's PageText; it is the control's name for
// assistive technology there, here the control's semantics label.

import 'dart:async';

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class RadioPage extends StatefulWidget {
  const RadioPage({super.key});

  @override
  State<RadioPage> createState() => _RadioPageState();
}

class _RadioPageState extends State<RadioPage> {
  bool? _off;
  bool? _on = true;
  String? _size;
  String? _sorting = 'Album';
  String _quality = 'Low';
  bool _refusing = false;
  Timer? _answer;

  @override
  void dispose() {
    _answer?.cancel();
    super.dispose();
  }

  void _ask(String? quality) {
    _answer?.cancel();
    _answer = Timer(const Duration(seconds: 1), () {
      if (!_refusing) {
        setState(() => _quality = quality!);
      }
    });
  }

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      spacing: 0,
      children: <Widget>[
        const SectionTitle('States', topMargin: 0, titleSmall: true),
        RadioGroup<bool>(
          groupValue: _off,
          onChanged: (bool? value) => setState(() => _off = value),
          child: const _Labeled<bool>(label: 'Off', value: true),
        ),
        RadioGroup<bool>(
          groupValue: _on,
          onChanged: (bool? value) => setState(() => _on = value),
          child: const _Labeled<bool>(label: 'On', value: true),
        ),
        RadioGroup<bool>(
          onChanged: (bool? value) {},
          child: const _Labeled<bool>(
            label: 'Disabled, off',
            value: true,
            enabled: false,
          ),
        ),
        RadioGroup<bool>(
          groupValue: true,
          onChanged: (bool? value) {},
          child: const _Labeled<bool>(
            label: 'Disabled, on',
            value: true,
            enabled: false,
          ),
        ),
        const SectionTitle('Group', topMargin: 16, titleSmall: true),
        RadioGroup<String>(
          groupValue: _size,
          onChanged: (String? value) => setState(() => _size = value),
          child: Column(
            children: <Widget>[
              for (final String size in const <String>[
                'Small',
                'Medium',
                'Large',
              ])
                _Labeled<String>(label: size, value: size),
            ],
          ),
        ),
        PageText('Chosen: ${_size ?? 'none'}'),
        const SectionTitle('List tiles', topMargin: 16, titleSmall: true),
        RadioGroup<String>(
          groupValue: _sorting,
          onChanged: (String? value) => setState(() => _sorting = value),
          child: const Column(
            children: <Widget>[
              RadioListTile<String>(value: 'Album', title: Text('Album')),
              RadioListTile<String>(
                value: 'Artist',
                title: Text('Artist'),
                subtitle: Text('With the albums of each'),
              ),
              RadioListTile<String>(
                value: 'Recent',
                controlAffinity: ListTileControlAffinity.trailing,
                title: Text('Recently added'),
                secondary: Icon(Icons.schedule),
              ),
            ],
          ),
        ),
        const SectionTitle(
          "The app's model chooses",
          topMargin: 16,
          titleSmall: true,
        ),
        RadioGroup<String>(
          groupValue: _quality,
          onChanged: _ask,
          child: Column(
            children: <Widget>[
              for (final String quality in const <String>[
                'Low',
                'Normal',
                'High',
              ])
                RadioListTile<String>(value: quality, title: Text(quality)),
            ],
          ),
        ),
        // The switch draws no label: the text beside it
        Row(
          spacing: 16,
          children: <Widget>[
            Semantics(
              label: _refuseText,
              child: Switch(
                value: _refusing,
                onChanged: (bool value) => setState(() => _refusing = value),
              ),
            ),
            const Expanded(
              child: ExcludeSemantics(child: PageText(_refuseText)),
            ),
          ],
        ),
      ],
    );
  }

  // The switch's text, a value as on the Qt page (the switch's text, shown beside it)
  static const String _refuseText = 'Refuse';
}

/// A radio button with its text beside it, 8 apart. The text names it for
/// assistive technology.
class _Labeled<T> extends StatelessWidget {
  const _Labeled({
    required this.label,
    required this.value,
    this.enabled = true,
  });

  final String label;
  final T value;
  final bool enabled;

  @override
  Widget build(BuildContext context) {
    return Row(
      spacing: 8,
      children: <Widget>[
        Semantics(
          label: label,
          child: Radio<T>(value: value, enabled: enabled),
        ),
        Expanded(child: ExcludeSemantics(child: PageText(label))),
      ],
    );
  }
}
