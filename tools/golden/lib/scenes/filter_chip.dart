// FilterChip, centered. `container` is the chip's Material
// (lib/src/chip.dart:1385), `label` the line of its label, `tap_target` the
// outer box of the chip with the padding of the tap target (chip.dart:
// 1468-1483), `avatar` the glyph of the avatar's icon and `checkmark` the
// square the check mark is painted in.
//
// The check mark has no box of its own: the render object paints it into the
// box of the avatar's slot, three quarters of its height and an eighth in
// from its top left corner (chip.dart:2166-2171). That square is computed
// here from the slot's box, which is there with and without an avatar
// (chip.dart:1434-1438, 1861-1863).
//
// `label` is not selected and `selected` is; both have the interactive
// states. `select` is a chip that is selected (`selecting-<ms>`) or
// deselected (`deselecting-<ms>`) right after its first frame. `avatar` has
// an icon as its avatar, not selected (`enabled`) and selected (`selected`),
// where the check mark is painted over the avatar on a scrim.
//
// `delete` is a chip that can be deleted (`onDeleted`): `delete_icon` is the
// glyph of its delete icon, `Icons.clear` at 18 (lib/src/filter_chip.dart:
// 261). Disabled, the chip has no `onSelected` and keeps its delete icon.
// `delete_button` is the same chip with the pointer and the focus on the
// delete icon, which is a button of its own inside the chip (chip.dart:
// 1284-1304): the tab key reaches it after the chip, and the chip shows the
// focus with it. Its splash begins 100 ms after the touch went down, when the
// deadline of its tap ends the contest with the tap of the chip around it
// (pressDelay). It has no tooltip there (an empty message, lib/src/
// tooltip.dart:545-547): the "Delete" of the default would lie over the
// picture of the hovered state.
//
// `elevated` is FilterChip.elevated, not selected (`enabled`), selected and
// disabled.
//
// The parts are those of every chip; the other four are in chips.dart.

import 'package:flutter/gestures.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const String chipLabel = 'Albums';
const List<String> chipStates = <String>[
  'enabled',
  'hovered',
  'focused',
  'pressed-0150',
  'disabled',
];

final Finder _chip = find.byKey(targetKey);

// The slot of the avatar, the first of the chip's two AnimatedSwitchers
// (chip.dart:1434-1443)
final Finder _avatarSlot = inside(_chip, find.byType(AnimatedSwitcher)).first;

(Rect, double?)? _checkSquare(Element element, RenderBox scene) {
  final RenderBox slot = element.renderObject! as RenderBox;
  final Rect box = MatrixUtils.transformRect(
    slot.getTransformTo(scene),
    Offset.zero & slot.size,
  );
  final double height = box.height;
  return (
    Rect.fromLTWH(
      box.left + height * 0.125,
      box.top + height * 0.125,
      height * 0.75,
      height * 0.75,
    ),
    null,
  );
}

final Part chipCheckmark = Part.computed(
  'checkmark',
  PartKind.surface,
  _avatarSlot,
  _checkSquare,
);

// The delete icon of a chip that can be deleted (filter_chip.dart:261)
Finder chipDeleteIcon(IconData glyph) => inside(_chip, find.byIcon(glyph));

// The InkWell around it, which has the focus of the delete button
// (chip.dart:1291-1297)
Finder chipDeleteButton(IconData glyph) => find
    .ancestor(of: chipDeleteIcon(glyph), matching: find.byType(InkWell))
    .first;

List<Part> chipParts({
  Part? checkmark,
  bool avatar = false,
  bool deleteIcon = false,
  IconData deleteGlyph = Icons.clear,
}) => <Part>[
  Part.surface('container', materialOf(_chip)),
  Part.text('label', inside(_chip, find.text(chipLabel))),
  if (avatar) Part.icon('avatar', inside(_chip, find.byIcon(Icons.album))),
  ?checkmark,
  if (deleteIcon) Part.icon('delete_icon', chipDeleteIcon(deleteGlyph)),
  Part.tapTarget(),
];

Widget _filterChip({
  required bool selected,
  bool enabled = true,
  bool avatar = false,
  bool deletable = false,
  String? deleteTooltip,
  ValueChanged<bool>? onSelected,
}) => FilterChip(
  key: targetKey,
  label: const Text(chipLabel),
  avatar: avatar ? const Icon(Icons.album) : null,
  selected: selected,
  onSelected: enabled ? onSelected ?? (bool value) {} : null,
  onDeleted: deletable ? () {} : null,
  deleteButtonTooltipMessage: deleteTooltip,
);

/// A chip that is selected or deselected right after its first frame.
class _Selecting extends StatefulWidget {
  const _Selecting({required this.selects});

  final bool selects;

  @override
  State<_Selecting> createState() => _SelectingState();
}

class _SelectingState extends State<_Selecting> {
  late bool _selected = !widget.selects;

  @override
  Widget build(BuildContext context) => AtStart(
    onStart: (BuildContext context) =>
        setState(() => _selected = widget.selects),
    child: _filterChip(selected: _selected),
  );
}

final List<Scene> filterChipScenes = <Scene>[
  Scene(
    id: 'filter_chip/label',
    size: const Size(160, 80),
    states: chipStates,
    parts: chipParts(),
    builder: (SceneContext context) =>
        _filterChip(selected: false, enabled: !context.disabled),
  ),
  Scene(
    id: 'filter_chip/selected',
    size: const Size(160, 80),
    states: chipStates,
    parts: chipParts(checkmark: chipCheckmark),
    builder: (SceneContext context) =>
        _filterChip(selected: true, enabled: !context.disabled),
  ),
  Scene(
    id: 'filter_chip/select',
    size: const Size(160, 80),
    states: const <String>[
      'selecting-0060',
      'selecting-0120',
      'deselecting-0030',
    ],
    themes: const <String>['light'],
    parts: chipParts(checkmark: chipCheckmark),
    builder: (SceneContext context) =>
        _Selecting(selects: context.state.startsWith('selecting')),
  ),
  Scene(
    id: 'filter_chip/avatar',
    size: const Size(160, 80),
    states: const <String>['enabled', 'selected'],
    parts: chipParts(
      avatar: true,
      checkmark: chipCheckmark.only(const <String>{'selected'}),
    ),
    builder: (SceneContext context) =>
        _filterChip(selected: context.selected, avatar: true),
  ),
  Scene(
    id: 'filter_chip/delete',
    size: const Size(160, 80),
    states: const <String>['enabled', 'disabled'],
    parts: chipParts(deleteIcon: true),
    builder: (SceneContext context) => _filterChip(
      selected: false,
      enabled: !context.disabled,
      deletable: true,
    ),
  ),
  Scene(
    id: 'filter_chip/delete_button',
    size: const Size(160, 80),
    states: const <String>['hovered', 'focused', 'pressed-0150'],
    parts: chipParts(deleteIcon: true),
    target: chipDeleteIcon(Icons.clear),
    focusTarget: chipDeleteButton(Icons.clear),
    // The tap of the delete button competes with the chip's (framework:
    // gestures/tap.dart:212, gestures/constants.dart:14)
    pressDelay: kPressTimeout,
    builder: (SceneContext context) =>
        _filterChip(selected: false, deletable: true, deleteTooltip: ''),
  ),
  Scene(
    id: 'filter_chip/elevated',
    size: const Size(160, 80),
    states: const <String>['enabled', 'selected', 'disabled'],
    parts: chipParts(checkmark: chipCheckmark.only(const <String>{'selected'})),
    builder: (SceneContext context) => FilterChip.elevated(
      key: targetKey,
      label: const Text(chipLabel),
      selected: context.selected,
      onSelected: context.disabled ? null : (bool value) {},
    ),
  ),
];
