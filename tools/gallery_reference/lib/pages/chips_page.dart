// The counterpart of examples/gallery/pages/ChipsPage.qml.
//
// Chip, ActionChip, ChoiceChip and InputChip; the FilterChip has a page of its own. Chips
// that only show something, plain, with an avatar and with a delete button; chips that do
// something, counted below; chips of which one is chosen; chips for what the person put in,
// which can be selected and deleted; the elevated chips, the filter chip's too; and disabled
// ones. The chips of a section stand in a Wrap, 8 apart. A chip that is deleted goes, and the
// button below its section brings the deleted ones back.
//
// The lines "Taps" and "Chosen" are the Qt page's Label, a Text here. A chip is disabled
// without its callback, where the Qt page sets enabled false; the InputChip has isEnabled.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class ChipsPage extends StatefulWidget {
  const ChipsPage({super.key});

  @override
  State<ChipsPage> createState() => _ChipsPageState();
}

class _ChipsPageState extends State<ChipsPage> {
  final Set<String> _deleted = <String>{};
  final Set<String> _selected = <String>{};
  int _taps = 0;
  String _chosen = 'Week';
  String _elevatedChosen = 'Week';
  bool _onDevice = false;

  void _tap() => setState(() => _taps += 1);

  void _bringBack(List<String> labels) =>
      setState(() => _deleted.removeAll(labels));

  void _select(String label, bool selected) =>
      setState(() => selected ? _selected.add(label) : _selected.remove(label));

  static const List<String> _genres = <String>['Jazz', 'Rock', 'Classical'];
  static const List<String> _people = <String>['Ada', 'Grace', 'Alan'];
  static const List<String> _spans = <String>['Day', 'Week', 'Month'];

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      children: <Widget>[
        const SectionTitle('Chips', topMargin: 16, titleSmall: true),
        const _Chips(<Widget>[
          Chip(label: Text('1973')),
          Chip(label: Text('Album'), avatar: Icon(Icons.album)),
        ]),
        const SectionTitle(
          'Chips that can be deleted',
          topMargin: 16,
          titleSmall: true,
        ),
        _Chips(<Widget>[
          for (final String genre in _genres)
            if (!_deleted.contains(genre))
              Chip(
                label: Text(genre),
                onDeleted: () => setState(() => _deleted.add(genre)),
              ),
        ]),
        TextButton(
          onPressed: () => _bringBack(_genres),
          child: const Text('Bring back the genres'),
        ),
        const SectionTitle('Action chips', topMargin: 16, titleSmall: true),
        _Chips(<Widget>[
          ActionChip(
            label: const Text('Play all'),
            avatar: const Icon(Icons.play_arrow),
            onPressed: _tap,
          ),
          ActionChip(
            label: const Text('Something like it'),
            tooltip: 'Songs that go with this one',
            onPressed: _tap,
          ),
        ]),
        Text('Taps: $_taps'),
        const SectionTitle('Choice chips', topMargin: 16, titleSmall: true),
        _Chips(<Widget>[
          for (final String span in _spans)
            ChoiceChip(
              label: Text(span),
              selected: span == _chosen,
              onSelected: (bool selected) => setState(() => _chosen = span),
            ),
        ]),
        Text('Chosen: $_chosen'),
        const SectionTitle('Input chips', topMargin: 16, titleSmall: true),
        _Chips(<Widget>[
          for (final String person in _people)
            if (!_deleted.contains(person))
              InputChip(
                label: Text(person),
                avatar: const Icon(Icons.person),
                selected: _selected.contains(person),
                onSelected: (bool selected) => _select(person, selected),
                onDeleted: () => setState(() => _deleted.add(person)),
              ),
        ]),
        TextButton(
          onPressed: () => _bringBack(_people),
          child: const Text('Bring back the people'),
        ),
        const SectionTitle('Elevated', topMargin: 16, titleSmall: true),
        _Chips(<Widget>[
          ActionChip.elevated(
            label: const Text('Share'),
            avatar: const Icon(Icons.share),
            onPressed: _tap,
          ),
          FilterChip.elevated(
            label: const Text('On this device'),
            selected: _onDevice,
            onSelected: (bool selected) => setState(() => _onDevice = selected),
          ),
        ]),
        _Chips(<Widget>[
          for (final String span in _spans)
            ChoiceChip.elevated(
              label: Text(span),
              selected: span == _elevatedChosen,
              onSelected: (bool selected) =>
                  setState(() => _elevatedChosen = span),
            ),
        ]),
        const SectionTitle('Disabled', topMargin: 16, titleSmall: true),
        _Chips(<Widget>[
          const ActionChip(label: Text('Shuffle'), avatar: Icon(Icons.shuffle)),
          const ActionChip.elevated(label: Text('Download')),
          const ChoiceChip(label: Text('Year'), selected: true),
          InputChip(
            label: const Text('Edsger'),
            isEnabled: false,
            onDeleted: () {},
          ),
        ]),
      ],
    );
  }
}

/// The chips of a section.
class _Chips extends StatelessWidget {
  const _Chips(this.chips);

  final List<Widget> chips;

  @override
  Widget build(BuildContext context) =>
      Wrap(spacing: 8, runSpacing: 8, children: chips);
}
