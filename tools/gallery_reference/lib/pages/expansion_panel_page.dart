// The counterpart of examples/gallery/pages/ExpansionPanelPage.qml.
//
// ExpansionPanelList: panels of which any number is open, with a row in each body that
// removes its panel; a list with radio, where one panel is open at a time, the first of them
// from the start; and a list whose panels take the tap on the whole header and whose colors,
// gaps and duration are the page's own.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class ExpansionPanelPage extends StatefulWidget {
  const ExpansionPanelPage({super.key});

  @override
  State<ExpansionPanelPage> createState() => _ExpansionPanelPageState();
}

class _ExpansionPanelPageState extends State<ExpansionPanelPage> {
  static const List<String> _sizes = <String>['Small', 'Medium', 'Large'];
  static const List<String> _times = <String>['Morning', 'Evening'];

  final List<String> _panels = <String>[
    'Panel 1',
    'Panel 2',
    'Panel 3',
    'Panel 4',
  ];
  final Set<String> _open = <String>{};
  final Set<int> _openTimes = <int>{};

  @override
  Widget build(BuildContext context) {
    final ColorScheme colors = Theme.of(context).colorScheme;
    return PageColumn(
      sideMargin: 0,
      spacing: 0,
      children: <Widget>[
        const SectionTitle(
          'Any number open',
          topMargin: 0,
          sideMargin: 16,
          titleSmall: true,
        ),
        Padding(
          padding: const EdgeInsets.fromLTRB(16, 8, 16, 0),
          child: ExpansionPanelList(
            expansionCallback: (int index, bool expanded) => setState(() {
              if (expanded) {
                _open.add(_panels[index]);
              } else {
                _open.remove(_panels[index]);
              }
            }),
            children: <ExpansionPanel>[
              for (final String panel in _panels)
                ExpansionPanel(
                  isExpanded: _open.contains(panel),
                  headerBuilder: (BuildContext context, bool expanded) =>
                      ListTile(title: Text(panel)),
                  body: ListTile(
                    title: const Text('Remove this panel'),
                    subtitle: const Text('The panels below move up'),
                    trailing: const Icon(Icons.delete),
                    onTap: () => setState(() => _panels.remove(panel)),
                  ),
                ),
            ],
          ),
        ),
        const SectionTitle(
          'One open at a time',
          topMargin: 24,
          sideMargin: 16,
          titleSmall: true,
        ),
        Padding(
          padding: const EdgeInsets.fromLTRB(16, 8, 16, 0),
          child: ExpansionPanelList.radio(
            initialOpenPanelValue: 0,
            children: <ExpansionPanelRadio>[
              for (int i = 0; i < _sizes.length; ++i)
                ExpansionPanelRadio(
                  value: i,
                  headerBuilder: (BuildContext context, bool expanded) =>
                      ListTile(title: Text(_sizes[i])),
                  body: const ListTile(title: Text('Inside')),
                ),
            ],
          ),
        ),
        const SectionTitle(
          'The whole header takes the tap',
          topMargin: 24,
          sideMargin: 16,
          titleSmall: true,
        ),
        Padding(
          padding: const EdgeInsets.fromLTRB(16, 8, 16, 0),
          child: ExpansionPanelList(
            animationDuration: const Duration(milliseconds: 400),
            dividerColor: colors.primary,
            elevation: 4,
            expandIconColor: colors.primary,
            expandedHeaderPadding: EdgeInsets.zero,
            materialGapSize: 8,
            expansionCallback: (int index, bool expanded) => setState(() {
              if (expanded) {
                _openTimes.add(index);
              } else {
                _openTimes.remove(index);
              }
            }),
            children: <ExpansionPanel>[
              for (int i = 0; i < _times.length; ++i)
                ExpansionPanel(
                  backgroundColor: colors.surfaceContainer,
                  canTapOnHeader: true,
                  isExpanded: _openTimes.contains(i),
                  headerBuilder: (BuildContext context, bool expanded) =>
                      ListTile(title: Text(_times[i])),
                  body: const ListTile(title: Text('Inside')),
                ),
            ],
          ),
        ),
      ],
    );
  }
}
