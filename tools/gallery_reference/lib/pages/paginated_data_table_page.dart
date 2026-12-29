// The counterpart of examples/gallery/pages/PaginatedDataTablePage.qml.
//
// PaginatedDataTable: 53 rows that are sorted by a tap on a heading, are selected and are shown
// in pages of a size to choose; and one whose rows come only after a moment, with the first and
// last page a tap away.

import 'dart:async';
import 'dart:math' as math;

import 'package:material_ui/material_ui.dart';

import '../section.dart';

const List<String> _names = <String>[
  'Alpha',
  'Beta',
  'Delta',
  'Gamma',
  'Omega',
];

String _name(int row) => '${_names[row % 5]} ${row + 1}';
int _count(int row) => (row * 37) % 100;

class _Items extends DataTableSource {
  final List<int> _order = List<int>.generate(53, (int index) => index);
  final Set<int> _chosen = <int>{};

  void sort(int column, bool ascending) {
    _order.sort((int a, int b) {
      final int order = column == 0
          ? _name(a).compareTo(_name(b))
          : _count(a).compareTo(_count(b));
      return (order == 0 ? a - b : order) * (ascending ? 1 : -1);
    });
    notifyListeners();
  }

  void selectNone() {
    _chosen.clear();
    notifyListeners();
  }

  @override
  int get rowCount => _order.length;

  @override
  bool get isRowCountApproximate => false;

  @override
  int get selectedRowCount => _chosen.length;

  @override
  DataRow? getRow(int index) {
    if (index >= _order.length) {
      return null;
    }
    final int number = _order[index];
    return DataRow.byIndex(
      index: index,
      selected: _chosen.contains(number),
      onSelectChanged: (bool? selected) {
        if (selected ?? false) {
          _chosen.add(number);
        } else {
          _chosen.remove(number);
        }
        notifyListeners();
      },
      cells: <DataCell>[
        DataCell(Text(_name(number))),
        DataCell(Text('${_count(number)}')),
      ],
    );
  }
}

/// Rows that come a second after their page was shown.
class _Later extends DataTableSource {
  int _loaded = 5;
  Timer? _loading;

  void load(int end) {
    _loading?.cancel();
    _loading = Timer(const Duration(seconds: 1), () {
      _loaded = math.max(_loaded, end);
      notifyListeners();
    });
  }

  @override
  void dispose() {
    _loading?.cancel();
    super.dispose();
  }

  @override
  int get rowCount => 18;

  @override
  bool get isRowCountApproximate => false;

  @override
  int get selectedRowCount => 0;

  @override
  DataRow? getRow(int index) => index >= _loaded
      ? null
      : DataRow.byIndex(
          index: index,
          cells: <DataCell>[
            DataCell(Text('Row ${index + 1}')),
            DataCell(Text('${_count(index)}')),
          ],
        );
}

class PaginatedDataTablePage extends StatefulWidget {
  const PaginatedDataTablePage({super.key});

  @override
  State<PaginatedDataTablePage> createState() => _PaginatedDataTablePageState();
}

class _PaginatedDataTablePageState extends State<PaginatedDataTablePage> {
  final _Items _items = _Items();
  final _Later _later = _Later();
  int _rowsPerPage = 5;
  int? _sortColumn;
  bool _ascending = true;

  @override
  void dispose() {
    _items.dispose();
    _later.dispose();
    super.dispose();
  }

  void _sort(int column, bool ascending) {
    setState(() {
      _sortColumn = column;
      _ascending = ascending;
    });
    _items.sort(column, ascending);
  }

  @override
  Widget build(BuildContext context) => PageColumn(
    sideMargin: 0,
    spacing: 0,
    children: <Widget>[
      const SectionTitle(
        'Pages of many rows',
        topMargin: 0,
        sideMargin: 16,
        titleSmall: true,
      ),
      Padding(
        padding: const EdgeInsets.fromLTRB(12, 8, 12, 0),
        child: SizedBox(
          width: double.infinity,
          child: PaginatedDataTable(
            header: const Text('Items'),
            actions: <Widget>[
              IconButton(
                icon: const Icon(Icons.clear_all),
                tooltip: 'Select none',
                onPressed: _items.selectNone,
              ),
            ],
            availableRowsPerPage: const <int>[5, 10, 20, 50],
            rowsPerPage: _rowsPerPage,
            onRowsPerPageChanged: (int? rows) =>
                setState(() => _rowsPerPage = rows ?? _rowsPerPage),
            sortColumnIndex: _sortColumn,
            sortAscending: _ascending,
            source: _items,
            columns: <DataColumn>[
              DataColumn(label: const Text('Name'), onSort: _sort),
              DataColumn(
                label: const Text('Count'),
                numeric: true,
                onSort: _sort,
              ),
            ],
          ),
        ),
      ),
      const SectionTitle(
        'Rows that come later',
        topMargin: 24,
        sideMargin: 16,
        titleSmall: true,
      ),
      Padding(
        padding: const EdgeInsets.fromLTRB(12, 8, 12, 0),
        child: SizedBox(
          width: double.infinity,
          child: PaginatedDataTable(
            rowsPerPage: 5,
            showEmptyRows: false,
            showFirstLastButtons: true,
            onPageChanged: (int first) => _later.load(first + 5),
            source: _later,
            columns: const <DataColumn>[
              DataColumn(label: Text('Name')),
              DataColumn(label: Text('Count'), numeric: true),
            ],
          ),
        ),
      ),
    ],
  );
}
