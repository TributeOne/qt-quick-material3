// The counterpart of examples/gallery/pages/DataTablePage.qml.
//
// DataTable: rows that can be selected, from a model that a tap on a heading sorts; cells that
// take a tap themselves, one of them to give what is missing; and a grid with colors and column
// widths of its own. Each fills the page and scrolls sideways where the page is narrower than it.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class _Row {
  _Row(this.name, this.count, this.size, {this.chosen = false});

  final String name;
  final int count;
  final int size;
  bool chosen;
}

class DataTablePage extends StatefulWidget {
  const DataTablePage({super.key});

  @override
  State<DataTablePage> createState() => _DataTablePageState();
}

class _DataTablePageState extends State<DataTablePage> {
  final List<_Row> _rows = <_Row>[
    _Row('Alpha', 12, 340),
    _Row('Beta', 3, 1200, chosen: true),
    _Row('Delta', 89, 75),
    _Row('Gamma', 45, 610),
  ];
  int _sortColumn = 0;
  bool _ascending = true;
  bool _given = false;
  bool _on = false;

  void _sort(int column, bool ascending) => setState(() {
    _sortColumn = column;
    _ascending = ascending;
    _rows.sort((_Row a, _Row b) {
      final int order = switch (column) {
        0 => a.name.compareTo(b.name),
        1 => a.count.compareTo(b.count),
        _ => a.size.compareTo(b.size),
      };
      return ascending ? order : -order;
    });
  });

  Widget _sideways(Widget table) => Padding(
    padding: const EdgeInsets.only(top: 8),
    child: LayoutBuilder(
      builder: (BuildContext context, BoxConstraints constraints) =>
          SingleChildScrollView(
            scrollDirection: Axis.horizontal,
            child: ConstrainedBox(
              constraints: BoxConstraints(minWidth: constraints.maxWidth),
              child: table,
            ),
          ),
    ),
  );

  @override
  Widget build(BuildContext context) {
    final ColorScheme colors = Theme.of(context).colorScheme;
    return PageColumn(
      sideMargin: 0,
      spacing: 0,
      children: <Widget>[
        const SectionTitle(
          'Sorted and selected',
          topMargin: 0,
          sideMargin: 16,
          titleSmall: true,
        ),
        _sideways(
          DataTable(
            sortColumnIndex: _sortColumn,
            sortAscending: _ascending,
            columns: <DataColumn>[
              DataColumn(label: const Text('Name'), onSort: _sort),
              DataColumn(
                label: const Text('Count'),
                numeric: true,
                tooltip: 'How many there are',
                onSort: _sort,
              ),
              DataColumn(
                label: const Text('Size'),
                numeric: true,
                onSort: _sort,
              ),
            ],
            rows: <DataRow>[
              for (final _Row row in _rows)
                DataRow(
                  selected: row.chosen,
                  onSelectChanged: (bool? selected) =>
                      setState(() => row.chosen = selected ?? false),
                  cells: <DataCell>[
                    DataCell(Text(row.name)),
                    DataCell(Text('${row.count}')),
                    DataCell(Text('${row.size}')),
                  ],
                ),
            ],
          ),
        ),
        const SectionTitle(
          'Cells that take a tap',
          topMargin: 24,
          sideMargin: 16,
          titleSmall: true,
        ),
        _sideways(
          DataTable(
            columns: const <DataColumn>[
              DataColumn(label: Text('Name')),
              DataColumn(label: Text('Note')),
            ],
            rows: <DataRow>[
              DataRow(
                cells: <DataCell>[
                  const DataCell(Text('Alpha')),
                  DataCell(
                    Text(_given ? 'A note' : 'Tap to add'),
                    placeholder: !_given,
                    showEditIcon: true,
                    onTap: () => setState(() => _given = !_given),
                  ),
                ],
              ),
              DataRow(
                cells: <DataCell>[
                  const DataCell(Text('Beta')),
                  DataCell(
                    Switch(
                      value: _on,
                      onChanged: (bool on) => setState(() => _on = on),
                    ),
                  ),
                ],
              ),
            ],
          ),
        ),
        const SectionTitle(
          'A grid',
          topMargin: 24,
          sideMargin: 16,
          titleSmall: true,
        ),
        Padding(
          padding: const EdgeInsets.fromLTRB(16, 8, 16, 0),
          child: DataTable(
            border: TableBorder.all(
              color: colors.outline,
              borderRadius: BorderRadius.circular(12),
            ),
            columnSpacing: 24,
            dataRowMaxHeight: double.infinity,
            horizontalMargin: 16,
            columns: const <DataColumn>[
              DataColumn(label: Text('Day'), columnWidth: FixedColumnWidth(96)),
              DataColumn(
                label: Text('Plan'),
                columnWidth: FlexColumnWidth(),
                headingRowAlignment: MainAxisAlignment.center,
              ),
            ],
            rows: <DataRow>[
              DataRow(
                color: WidgetStatePropertyAll<Color?>(colors.surfaceContainer),
                cells: const <DataCell>[
                  DataCell(Text('Monday')),
                  DataCell(
                    Text(
                      'The rows grow with a text that needs more than one line, '
                      'as this one does on a narrow page.',
                    ),
                  ),
                ],
              ),
              const DataRow(
                cells: <DataCell>[
                  DataCell(Text('Tuesday')),
                  DataCell(Text('Nothing yet')),
                ],
              ),
            ],
          ),
        ),
      ],
    );
  }
}
