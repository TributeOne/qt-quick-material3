// PaginatedDataTable (lib/src/paginated_data_table.dart:78).
//
// `container` is the surface of its card, `title` the text of the header,
// `action` the glyph of the button in it, `heading_<c>` and `cell_<r>_<c>` the
// lines in the cells, `per_page`, `value` and `info` the texts of the footer,
// `drop` the arrow beside the number of rows, `first`, `previous`, `next` and
// `last` the glyphs of the buttons.
//
// `plain` is the second page of three with everything the footer can have.
// `selected` has two selected rows, one of them on this page. `last_page` is
// not full and has no empty rows, `empty_row` has one and no header.
// `narrow` is narrower than its table and its footer. `mirrored` is `plain`
// from right to left. The card is given the width of the scene, and the table
// fills it. A scene is as high as the card wants to be: its Column takes all the
// height it may have (:642), and would be higher in a higher scene.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const List<String> _names = <String>[
  'Alpha',
  'Beta',
  'Gamma',
  'Delta',
  'Epsilon',
  'Zeta',
  'Eta',
  'Theta',
];

class _Source extends DataTableSource {
  _Source({this.selected = const <int>{}, this.selectable = false});

  final Set<int> selected;
  final bool selectable;

  @override
  int get rowCount => _names.length;

  @override
  bool get isRowCountApproximate => false;

  @override
  int get selectedRowCount => selected.length;

  @override
  DataRow? getRow(int index) => DataRow(
    selected: selected.contains(index),
    onSelectChanged: selectable ? (bool? value) {} : null,
    cells: <DataCell>[
      DataCell(Text(_names[index])),
      DataCell(Text('${(index + 1) * 12}')),
    ],
  );
}

Part _text(String name, String text) => Part.text(name, find.text(text));

Widget _table({
  String? header = 'Items',
  Set<int> selected = const <int>{},
  bool selectable = false,
  int first = 0,
  bool everything = false,
  bool showEmptyRows = true,
}) => SizedBox(
  width: double.infinity,
  child: PaginatedDataTable(
    header: header == null ? null : Text(header),
    actions: header == null
        ? null
        : <Widget>[IconButton(onPressed: () {}, icon: const Icon(Icons.add))],
    columns: const <DataColumn>[
      DataColumn(label: Text('Name')),
      DataColumn(label: Text('Count'), numeric: true),
    ],
    source: _Source(selected: selected, selectable: selectable),
    rowsPerPage: 3,
    availableRowsPerPage: const <int>[3, 5, 10],
    onRowsPerPageChanged: everything ? (int? rows) {} : null,
    showFirstLastButtons: everything,
    initialFirstRowIndex: first,
    showEmptyRows: showEmptyRows,
  ),
);

final Part _container = Part.surface(
  'container',
  find.byType(Card),
  (Rect rect, Element element, RenderBox scene) => rect.deflate(4),
);

final List<Part> _plainParts = <Part>[
  _container,
  _text('title', 'Items'),
  Part.icon('action', find.byIcon(Icons.add)),
  _text('heading_0', 'Name'),
  _text('heading_1', 'Count'),
  _text('cell_0_0', 'Delta'),
  _text('cell_0_1', '48'),
  _text('cell_1_0', 'Epsilon'),
  _text('cell_1_1', '60'),
  _text('cell_2_0', 'Zeta'),
  _text('cell_2_1', '72'),
  _text('per_page', 'Rows per page:'),
  _text('value', '3'),
  Part.icon('drop', find.byIcon(Icons.arrow_drop_down)),
  _text('info', '4–6 of 8'),
  Part.icon('first', find.byIcon(Icons.skip_previous)),
  Part.icon('previous', find.byIcon(Icons.chevron_left)),
  Part.icon('next', find.byIcon(Icons.chevron_right)),
  Part.icon('last', find.byIcon(Icons.skip_next)),
];

final List<Scene> paginatedDataTableScenes = <Scene>[
  Scene(
    id: 'paginated_data_table/plain',
    size: const Size(600, 328),
    alignment: Alignment.topLeft,
    parts: _plainParts,
    builder: (SceneContext context) => _table(first: 3, everything: true),
  ),
  Scene(
    id: 'paginated_data_table/mirrored',
    size: const Size(600, 328),
    alignment: Alignment.topLeft,
    themes: const <String>['light'],
    parts: _plainParts,
    builder: (SceneContext context) => Directionality(
      textDirection: TextDirection.rtl,
      child: _table(first: 3, everything: true),
    ),
  ),
  Scene(
    id: 'paginated_data_table/selected',
    size: const Size(480, 328),
    alignment: Alignment.topLeft,
    parts: <Part>[
      _container,
      _text('title', '2 items selected'),
      Part.icon('action', find.byIcon(Icons.add)),
      _text('heading_0', 'Name'),
      _text('heading_1', 'Count'),
      _text('cell_0_0', 'Alpha'),
      _text('cell_0_1', '12'),
      _text('cell_1_0', 'Beta'),
      _text('cell_1_1', '24'),
      _text('cell_2_0', 'Gamma'),
      _text('cell_2_1', '36'),
      _text('info', '1–3 of 8'),
      Part.icon('previous', find.byIcon(Icons.chevron_left)),
      Part.icon('next', find.byIcon(Icons.chevron_right)),
    ],
    builder: (SceneContext context) =>
        _table(selected: const <int>{1, 6}, selectable: true),
  ),
  Scene(
    id: 'paginated_data_table/last_page',
    size: const Size(480, 328),
    alignment: Alignment.topLeft,
    themes: const <String>['light'],
    parts: <Part>[
      _container,
      _text('title', 'Items'),
      Part.icon('action', find.byIcon(Icons.add)),
      _text('heading_0', 'Name'),
      _text('heading_1', 'Count'),
      _text('cell_0_0', 'Eta'),
      _text('cell_0_1', '84'),
      _text('cell_1_0', 'Theta'),
      _text('cell_1_1', '96'),
      _text('info', '7–8 of 8'),
      Part.icon('previous', find.byIcon(Icons.chevron_left)),
      Part.icon('next', find.byIcon(Icons.chevron_right)),
    ],
    builder: (SceneContext context) => _table(first: 6, showEmptyRows: false),
  ),
  Scene(
    id: 'paginated_data_table/empty_row',
    size: const Size(480, 264),
    alignment: Alignment.topLeft,
    themes: const <String>['light'],
    parts: <Part>[
      _container,
      _text('heading_0', 'Name'),
      _text('heading_1', 'Count'),
      _text('cell_0_0', 'Eta'),
      _text('cell_0_1', '84'),
      _text('cell_1_0', 'Theta'),
      _text('cell_1_1', '96'),
      _text('info', '7–8 of 8'),
      Part.icon('previous', find.byIcon(Icons.chevron_left)),
      Part.icon('next', find.byIcon(Icons.chevron_right)),
    ],
    builder: (SceneContext context) => _table(header: null, first: 6),
  ),
  Scene(
    id: 'paginated_data_table/narrow',
    size: const Size(200, 328),
    alignment: Alignment.topLeft,
    themes: const <String>['light'],
    parts: <Part>[
      _container,
      _text('title', 'Items'),
      Part.icon('action', find.byIcon(Icons.add)),
      _text('heading_0', 'Name'),
      _text('heading_1', 'Count'),
      _text('cell_0_0', 'Alpha'),
      _text('cell_0_1', '12'),
      _text('cell_1_0', 'Beta'),
      _text('cell_1_1', '24'),
      _text('cell_2_0', 'Gamma'),
      _text('cell_2_1', '36'),
      // the first button is cut off on ios
      Part.icon('previous', find.byIcon(Icons.chevron_left)),
      Part.icon('next', find.byIcon(Icons.chevron_right)),
      Part.icon('last', find.byIcon(Icons.skip_next)),
    ],
    builder: (SceneContext context) => _table(everything: true),
  ),
];
