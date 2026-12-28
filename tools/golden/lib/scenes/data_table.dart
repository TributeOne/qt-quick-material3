// DataTable (lib/src/data_table.dart:459) with DataColumn, DataRow and
// DataCell.
//
// `container` is the whole table, `heading_<c>` and `cell_<r>_<c>` the lines
// in its cells, `arrow` the glyph of the sorted column, on its way the box
// around it, `check_<r>` the box of 18 of a check box, `check_all` that of the
// heading. A scene is laid out in a box as wide as itself less 8 on each side;
// `plain`, `selectable` and `moving` let the table be as wide as it wants,
// the others give it that width.
//
// `plain` has a sorted column, a placeholder and two edit icons. `selectable`
// has a selected row, one that cannot be selected and one that is hovered,
// focused or pressed. `flexible` has a single text column, which gets the room
// that is left, a bottom border and rows with colors. `border` has a
// TableBorder with rounded corners and own margins. `narrow` has less width
// than its texts want and rows that grow. `alignment` has the other places of
// a heading and columns with a width of their own. `mirrored` is `plain` from
// right to left. `moving` is a sort arrow 75 ms after the column was sorted
// (appearing) or its order was turned (turning).

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

DataColumn _column(
  String text, {
  bool numeric = false,
  bool sorts = false,
  TableColumnWidth? width,
  MainAxisAlignment? alignment,
}) => DataColumn(
  label: Text(text),
  numeric: numeric,
  onSort: sorts ? (int index, bool ascending) {} : null,
  columnWidth: width,
  headingRowAlignment: alignment,
);

DataRow _row(
  List<String> texts, {
  bool selected = false,
  bool selectable = false,
  WidgetStateProperty<Color?>? color,
}) => DataRow(
  selected: selected,
  onSelectChanged: selectable ? (bool? value) {} : null,
  color: color,
  cells: <DataCell>[for (final String text in texts) DataCell(Text(text))],
);

/// A text that is in its scene once. A scene names every text it shows: what no
/// part is around is compared pixel by pixel, which two renderers of glyphs do
/// not pass.
Part _text(String name, String text) => Part.text(name, find.text(text));

/// The box of 18 in the middle of a check box (checkbox.dart:438).
Part _check(String name, int index) => Part.surface(
  name,
  find.byType(Checkbox).at(index),
  (Rect rect, Element element, RenderBox scene) =>
      Rect.fromCenter(center: rect.center, width: 18, height: 18),
);

final Part _container = Part.surface('container', find.byKey(targetKey));

/// The place of the table: up to the width of the scene, or just that.
Widget _place(Widget table, {bool tight = false}) => Padding(
  padding: const EdgeInsets.all(8),
  child: tight
      ? SizedBox(width: double.infinity, child: table)
      : Align(alignment: Alignment.topLeft, child: table),
);

Widget _plain() => DataTable(
  key: targetKey,
  sortColumnIndex: 0,
  columns: <DataColumn>[
    _column('Name', sorts: true),
    _column('Count', numeric: true, sorts: true),
    _column('Note'),
  ],
  rows: <DataRow>[
    _row(<String>['Alpha', '12', 'First']),
    const DataRow(
      cells: <DataCell>[
        DataCell(Text('Beta'), showEditIcon: true),
        DataCell(Text('3'), showEditIcon: true),
        DataCell(Text('None'), placeholder: true),
      ],
    ),
    _row(<String>['Gamma', '4567', 'Third']),
  ],
);

final List<Part> _plainParts = <Part>[
  _container,
  _text('heading_0', 'Name'),
  _text('heading_1', 'Count'),
  _text('heading_2', 'Note'),
  Part.icon('arrow', find.byIcon(Icons.arrow_upward).first),
  _text('cell_0_0', 'Alpha'),
  _text('cell_0_1', '12'),
  _text('cell_0_2', 'First'),
  _text('cell_1_0', 'Beta'),
  _text('cell_1_1', '3'),
  _text('cell_1_2', 'None'),
  _text('cell_2_0', 'Gamma'),
  _text('cell_2_1', '4567'),
  _text('cell_2_2', 'Third'),
  Part.icon('edit_0', find.byIcon(Icons.edit).first),
  Part.icon('edit_1', find.byIcon(Icons.edit).last),
];

/// A table whose arrow moves right after its first frame.
class _Moving extends StatefulWidget {
  const _Moving({required this.turns});

  final bool turns;

  @override
  State<_Moving> createState() => _MovingState();
}

class _MovingState extends State<_Moving> {
  bool _moved = false;

  @override
  Widget build(BuildContext context) => AtStart(
    onStart: (BuildContext context) => setState(() => _moved = true),
    child: _place(
      DataTable(
        key: targetKey,
        sortColumnIndex: widget.turns || _moved ? 0 : null,
        sortAscending: !widget.turns || !_moved,
        columns: <DataColumn>[_column('Name', sorts: true)],
        rows: <DataRow>[
          _row(<String>['Alpha']),
        ],
      ),
    ),
  );
}

final List<Scene> dataTableScenes = <Scene>[
  Scene(
    id: 'data_table/plain',
    size: const Size(480, 216),
    alignment: Alignment.topLeft,
    parts: _plainParts,
    builder: (SceneContext context) => _place(_plain()),
  ),
  Scene(
    id: 'data_table/mirrored',
    size: const Size(480, 216),
    alignment: Alignment.topLeft,
    themes: const <String>['light'],
    parts: _plainParts,
    builder: (SceneContext context) => Directionality(
      textDirection: TextDirection.rtl,
      child: _place(_plain()),
    ),
  ),
  Scene(
    id: 'data_table/selectable',
    size: const Size(360, 264),
    alignment: Alignment.topLeft,
    states: const <String>['enabled', 'hovered', 'focused', 'pressed-0150'],
    // the row Alpha, whose middle the table's is not
    target: find.text('Alpha'),
    // the cell of its check box
    focusTarget: find.byType(TableRowInkWell).first,
    pressAt: const Offset(8, 10),
    parts: <Part>[
      _container,
      _text('heading_0', 'Name'),
      _text('heading_1', 'Count'),
      _text('cell_0_0', 'Alpha'),
      _text('cell_0_1', '12'),
      _text('cell_1_0', 'Beta'),
      _text('cell_1_1', '3'),
      _text('cell_2_0', 'Gamma'),
      _text('cell_2_1', '4567'),
      _text('cell_3_0', 'Delta'),
      _text('cell_3_1', '89'),
      _check('check_all', 0),
      _check('check_0', 1),
      _check('check_1', 2),
      _check('check_2', 3),
    ],
    builder: (SceneContext context) => _place(
      DataTable(
        key: targetKey,
        columns: <DataColumn>[_column('Name'), _column('Count', numeric: true)],
        rows: <DataRow>[
          _row(<String>['Alpha', '12'], selectable: true),
          _row(<String>['Beta', '3'], selectable: true, selected: true),
          _row(<String>['Gamma', '4567']),
          _row(<String>['Delta', '89'], selectable: true, selected: true),
        ],
      ),
    ),
  ),
  Scene(
    id: 'data_table/flexible',
    size: const Size(480, 216),
    alignment: Alignment.topLeft,
    parts: <Part>[
      _container,
      _text('heading_0', 'Count'),
      _text('heading_1', 'Name'),
      _text('heading_2', 'Size'),
      _text('cell_0_0', '12'),
      _text('cell_0_1', 'Alpha'),
      _text('cell_0_2', '1'),
      Part.text('cell_1_0', find.text('3').first),
      _text('cell_1_1', 'Beta'),
      _text('cell_1_2', '2'),
      _text('cell_2_0', '4567'),
      _text('cell_2_1', 'Gamma'),
      Part.text('cell_2_2', find.text('3').last),
    ],
    builder: (SceneContext context) => _place(
      tight: true,
      DataTable(
        key: targetKey,
        showBottomBorder: true,
        dividerThickness: 2,
        headingRowColor: WidgetStatePropertyAll<Color?>(
          context.colors.surfaceContainerHigh,
        ),
        dataRowColor: WidgetStatePropertyAll<Color?>(
          context.colors.surfaceContainerLow,
        ),
        columns: <DataColumn>[
          _column('Count', numeric: true),
          _column('Name'),
          _column('Size', numeric: true),
        ],
        rows: <DataRow>[
          _row(<String>['12', 'Alpha', '1']),
          _row(
            <String>['3', 'Beta', '2'],
            color: WidgetStatePropertyAll<Color?>(
              context.colors.primaryContainer,
            ),
          ),
          _row(<String>['4567', 'Gamma', '3']),
        ],
      ),
    ),
  ),
  Scene(
    id: 'data_table/border',
    size: const Size(360, 216),
    alignment: Alignment.topLeft,
    parts: <Part>[
      _container,
      _text('heading_0', 'Name'),
      _text('heading_1', 'Note'),
      _text('cell_0_0', 'Alpha'),
      _text('cell_0_1', 'First'),
      _text('cell_1_0', 'Beta'),
      _text('cell_1_1', 'Second'),
      _check('check_0', 1),
    ],
    builder: (SceneContext context) => _place(
      tight: true,
      DataTable(
        key: targetKey,
        border: TableBorder.all(
          color: context.colors.primary,
          width: 2,
          borderRadius: BorderRadius.circular(12),
        ),
        horizontalMargin: 16,
        columnSpacing: 24,
        checkboxHorizontalMargin: 10,
        headingRowHeight: 40,
        dataRowMinHeight: 32,
        dataRowMaxHeight: 32,
        columns: <DataColumn>[_column('Name'), _column('Note')],
        rows: <DataRow>[
          _row(<String>['Alpha', 'First'], selectable: true),
          _row(<String>['Beta', 'Second'], selectable: true),
        ],
      ),
    ),
  ),
  Scene(
    id: 'data_table/narrow',
    size: const Size(320, 296),
    alignment: Alignment.topLeft,
    themes: const <String>['light'],
    parts: <Part>[
      _container,
      _text('heading_0', 'Name'),
      _text('heading_1', 'Note'),
      _text('cell_0_0', 'Alpha'),
      _text('cell_0_1', 'A note that is too long for one line of the table'),
      _text('cell_1_0', 'Beta, which has two words more'),
      _text('cell_1_1', 'Second'),
    ],
    builder: (SceneContext context) => _place(
      tight: true,
      DataTable(
        key: targetKey,
        dataRowMaxHeight: double.infinity,
        columns: <DataColumn>[_column('Name'), _column('Note')],
        rows: <DataRow>[
          _row(<String>[
            'Alpha',
            'A note that is too long for one line of the table',
          ]),
          _row(<String>['Beta, which has two words more', 'Second']),
        ],
      ),
    ),
  ),
  Scene(
    id: 'data_table/alignment',
    size: const Size(560, 120),
    alignment: Alignment.topLeft,
    themes: const <String>['light'],
    parts: <Part>[
      _container,
      _text('heading_0', 'Start'),
      _text('heading_1', 'Center'),
      _text('heading_2', 'End'),
      _text('heading_3', 'Even'),
      Part.icon('arrow', find.byIcon(Icons.arrow_upward).at(1)),
      _text('cell_0_0', 'a'),
      _text('cell_0_1', 'b'),
      _text('cell_0_2', 'c'),
      _text('cell_0_3', 'd'),
    ],
    builder: (SceneContext context) => _place(
      tight: true,
      DataTable(
        key: targetKey,
        sortColumnIndex: 1,
        sortAscending: false,
        columnSpacing: 16,
        columns: <DataColumn>[
          _column('Start', width: const FixedColumnWidth(110), sorts: true),
          _column(
            'Center',
            width: const FractionColumnWidth(0.25),
            sorts: true,
            alignment: MainAxisAlignment.center,
          ),
          _column(
            'End',
            width: const MaxColumnWidth(
              IntrinsicColumnWidth(),
              FixedColumnWidth(90),
            ),
            alignment: MainAxisAlignment.end,
          ),
          _column(
            'Even',
            width: const FlexColumnWidth(),
            sorts: true,
            numeric: true,
            alignment: MainAxisAlignment.spaceEvenly,
          ),
        ],
        rows: <DataRow>[
          _row(<String>['a', 'b', 'c', 'd']),
        ],
      ),
    ),
  ),
  Scene(
    id: 'data_table/moving',
    size: const Size(160, 120),
    alignment: Alignment.topLeft,
    states: const <String>['appearing-0075', 'turning-0075'],
    themes: const <String>['light'],
    parts: <Part>[
      _container,
      _text('heading_0', 'Name'),
      _text('cell_0_0', 'Alpha'),
      Part.icon('arrow', find.byIcon(Icons.arrow_upward)),
    ],
    builder: (SceneContext context) =>
        _Moving(turns: context.state.startsWith('turning')),
  ),
];
