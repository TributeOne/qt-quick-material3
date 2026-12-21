// The counterpart of examples/gallery/pages/SegmentedButtonPage.qml.
//
// SegmentedButton: three segments at their own width, two buttons as wide as the page,
// a disabled button, a disabled segment, a multiple selection that may be empty, segments
// with icons, segments with icons only and a button without the check. Every button takes
// taps the way an app does: onSelectionChanged writes selected. Below each a line names the
// selection.
//
// Full width is expandedInsets EdgeInsets.zero (segmented_button.dart:713-721): the
// page's content width, 16 from each edge. The line below a button is the Qt page's
// Label, a Text here: the labels of the selected segments in their order, "none" when
// nothing is selected. A segment with an icon only has its label as tooltip, as the Qt
// page's segments without a label have. The whole button is disabled with
// onSelectionChanged null, where the Qt page sets enabled false.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class SegmentedButtonPage extends StatelessWidget {
  const SegmentedButtonPage({super.key});

  static const List<String> _days = <String>['Day', 'Week', 'Month'];

  @override
  Widget build(BuildContext context) {
    return const PageColumn(
      children: <Widget>[
        SectionTitle('Three segments', topMargin: 16, titleSmall: true),
        _Segments(labels: _days, initial: <String>{'Week'}),
        SectionTitle('Full width', topMargin: 16, titleSmall: true),
        _Segments(
          labels: <String>['No code', 'Owner code', 'Invitation code'],
          initial: <String>{'No code'},
          fullWidth: true,
        ),
        SectionTitle('Filter', topMargin: 16, titleSmall: true),
        _Segments(
          labels: <String>['All', 'Bookmarked', 'On this device'],
          initial: <String>{'All'},
          fullWidth: true,
        ),
        SectionTitle('Disabled', topMargin: 16, titleSmall: true),
        _Segments(
          labels: <String>['1 day', '7 days', '30 days'],
          initial: <String>{'7 days'},
          enabled: false,
        ),
        SectionTitle('Disabled segment', topMargin: 16, titleSmall: true),
        _Segments(
          labels: _days,
          initial: <String>{'Day'},
          disabled: <String>{'Month'},
        ),
        SectionTitle('Multiple selection', topMargin: 16, titleSmall: true),
        _Segments(
          labels: <String>['S', 'M', 'L', 'XL'],
          initial: <String>{'M', 'L'},
          multiSelectionEnabled: true,
          emptySelectionAllowed: true,
        ),
        SectionTitle('With icons', topMargin: 16, titleSmall: true),
        _Segments(
          labels: _days,
          initial: <String>{'Week'},
          icons: <IconData>[
            Icons.calendar_view_day,
            Icons.calendar_view_week,
            Icons.calendar_view_month,
          ],
        ),
        SectionTitle('Icons only', topMargin: 16, titleSmall: true),
        _Segments(
          labels: _days,
          initial: <String>{'Week'},
          icons: <IconData>[
            Icons.calendar_view_day,
            Icons.calendar_view_week,
            Icons.calendar_view_month,
          ],
          iconsOnly: true,
        ),
        SectionTitle('No check', topMargin: 16, titleSmall: true),
        _Segments(
          labels: _days,
          initial: <String>{'Week'},
          showSelectedIcon: false,
        ),
      ],
    );
  }
}

/// A segmented button with a segment per label, and the line that shows its
/// selection.
class _Segments extends StatefulWidget {
  const _Segments({
    required this.labels,
    required this.initial,
    this.icons,
    this.disabled = const <String>{},
    this.enabled = true,
    this.fullWidth = false,
    this.multiSelectionEnabled = false,
    this.emptySelectionAllowed = false,
    this.showSelectedIcon = true,
    this.iconsOnly = false,
  });

  final List<String> labels;
  final Set<String> initial;

  /// The icon of each segment, in the order of [labels].
  final List<IconData>? icons;

  /// The segments that are disabled.
  final Set<String> disabled;

  /// False disables the whole button.
  final bool enabled;
  final bool fullWidth;
  final bool multiSelectionEnabled;
  final bool emptySelectionAllowed;
  final bool showSelectedIcon;

  /// Segments without a label: the icon alone, the label as the tooltip.
  final bool iconsOnly;

  @override
  State<_Segments> createState() => _SegmentsState();
}

class _SegmentsState extends State<_Segments> {
  late Set<String> _selected = widget.initial;

  String get _selection {
    final Iterable<String> chosen = widget.labels.where(_selected.contains);
    return chosen.isEmpty ? 'none' : chosen.join(', ');
  }

  @override
  Widget build(BuildContext context) {
    final List<IconData>? icons = widget.icons;
    final Widget button = SegmentedButton<String>(
      segments: <ButtonSegment<String>>[
        for (int i = 0; i < widget.labels.length; ++i)
          ButtonSegment<String>(
            value: widget.labels[i],
            label: widget.iconsOnly ? null : Text(widget.labels[i]),
            icon: icons == null ? null : Icon(icons[i]),
            tooltip: widget.iconsOnly ? widget.labels[i] : null,
            enabled: !widget.disabled.contains(widget.labels[i]),
          ),
      ],
      selected: _selected,
      onSelectionChanged: widget.enabled
          ? (Set<String> selected) => setState(() => _selected = selected)
          : null,
      multiSelectionEnabled: widget.multiSelectionEnabled,
      emptySelectionAllowed: widget.emptySelectionAllowed,
      showSelectedIcon: widget.showSelectedIcon,
      expandedInsets: widget.fullWidth ? EdgeInsets.zero : null,
    );
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      spacing: 8,
      children: <Widget>[
        if (widget.fullWidth)
          SizedBox(width: double.infinity, child: button)
        else
          button,
        Text('Selected: $_selection'),
      ],
    );
  }
}
