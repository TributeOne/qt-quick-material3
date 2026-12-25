// The counterpart of examples/gallery/pages/FilterChipPage.qml.
//
// FilterChip: chips that filter a library, chips with an icon as avatar, chips without the
// check mark, disabled chips, a chip with a tooltip and chips that can be deleted. The chips
// of a section stand in a Wrap, 8 apart. Every chip takes taps the way an app does:
// onSelected writes selected. Below each section a line names its selected chips. A chip
// that is deleted goes, and the button below its section brings the deleted ones back.
//
// The line below a section is the Qt page's Label, a Text here: the labels of the selected
// chips in their order, "none" when nothing is selected. A section is disabled with
// onSelected null, where the Qt page sets enabled false. A chip can be deleted with
// onDeleted, where the Qt page sets deletable; a deleted chip is left out of the Wrap,
// where the Qt page hides it.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class FilterChipPage extends StatelessWidget {
  const FilterChipPage({super.key});

  @override
  Widget build(BuildContext context) {
    return const PageColumn(
      children: <Widget>[
        SectionTitle('Filter chips', topMargin: 16, titleSmall: true),
        _Chips(
          labels: <String>[
            'Albums',
            'Artists',
            'Songs',
            'Playlists',
            'On this device',
          ],
          initial: <String>{'Albums'},
        ),
        SectionTitle('With avatars', topMargin: 16, titleSmall: true),
        _Chips(
          labels: <String>['Albums', 'Artists', 'Songs'],
          icons: <IconData?>[Icons.album, Icons.person, Icons.music_note],
          initial: <String>{'Artists'},
        ),
        SectionTitle('Without the check mark', topMargin: 16, titleSmall: true),
        _Chips(
          labels: <String>['Day', 'Week', 'Month'],
          initial: <String>{'Week'},
          showCheckmark: false,
        ),
        SectionTitle('Disabled', topMargin: 16, titleSmall: true),
        _Chips(
          labels: <String>['Albums', 'Artists', 'Songs'],
          icons: <IconData?>[null, null, Icons.music_note],
          initial: <String>{'Artists', 'Songs'},
          enabled: false,
        ),
        SectionTitle('With a tooltip', topMargin: 16, titleSmall: true),
        _Chips(
          labels: <String>['On this device'],
          initial: <String>{},
          tooltip: 'Only what is on this device',
        ),
        SectionTitle('That can be deleted', topMargin: 16, titleSmall: true),
        _Chips(
          labels: <String>['Jazz', 'Rock', 'Classical'],
          initial: <String>{'Rock'},
          deletable: true,
        ),
      ],
    );
  }
}

/// The chips of a section, one per label, and the line that shows which of
/// them are selected.
class _Chips extends StatefulWidget {
  const _Chips({
    required this.labels,
    required this.initial,
    this.icons,
    this.enabled = true,
    this.showCheckmark = true,
    this.tooltip,
    this.deletable = false,
  });

  final List<String> labels;
  final Set<String> initial;

  /// The avatar of each chip, in the order of [labels]; null for none.
  final List<IconData?>? icons;

  /// False disables every chip.
  final bool enabled;
  final bool showCheckmark;
  final String? tooltip;

  /// True gives every chip a delete icon, and the section a button that
  /// brings the deleted chips back.
  final bool deletable;

  @override
  State<_Chips> createState() => _ChipsState();
}

class _ChipsState extends State<_Chips> {
  late final Set<String> _selected = <String>{...widget.initial};
  final Set<String> _deleted = <String>{};

  String get _selection {
    final Iterable<String> chosen = widget.labels.where(_selected.contains);
    return chosen.isEmpty ? 'none' : chosen.join(', ');
  }

  @override
  Widget build(BuildContext context) {
    final List<IconData?>? icons = widget.icons;
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      spacing: 8,
      children: <Widget>[
        Wrap(
          spacing: 8,
          runSpacing: 8,
          children: <Widget>[
            for (int i = 0; i < widget.labels.length; ++i)
              if (!_deleted.contains(widget.labels[i]))
                FilterChip(
                  label: Text(widget.labels[i]),
                  avatar: icons == null || icons[i] == null
                      ? null
                      : Icon(icons[i]),
                  selected: _selected.contains(widget.labels[i]),
                  showCheckmark: widget.showCheckmark,
                  tooltip: widget.tooltip,
                  onSelected: widget.enabled
                      ? (bool selected) => setState(() {
                          if (selected) {
                            _selected.add(widget.labels[i]);
                          } else {
                            _selected.remove(widget.labels[i]);
                          }
                        })
                      : null,
                  // what a deletion does is the app's: here the chip goes, and
                  // is no longer selected
                  onDeleted: widget.deletable
                      ? () => setState(() {
                          _selected.remove(widget.labels[i]);
                          _deleted.add(widget.labels[i]);
                        })
                      : null,
                ),
          ],
        ),
        Text('Selected: $_selection'),
        if (widget.deletable)
          TextButton(
            onPressed: () => setState(_deleted.clear),
            child: const Text('Bring back'),
          ),
      ],
    );
  }
}
