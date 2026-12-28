// Chip, ActionChip, ChoiceChip and InputChip, each centered with the label
// "Albums". The parts are those of the filter chip (filter_chip.dart): all
// five are a RawChip (lib/src/chip.dart).
//
// `chip`: `label`, `avatar` (an icon as its avatar), `delete` (a chip with
// `onDeleted`, whose delete icon is `Icons.cancel`, chip.dart:52) and
// `delete_button`, the same chip with the pointer and the focus on that icon.
// A Chip takes no tap (tapEnabled false, chip.dart:767), so the tap of its
// delete button has no rival and its splash begins with the touch, where the
// filter chip's begins at the deadline. It has no tooltip there, as in
// `filter_chip/delete_button`.
//
// `action_chip`: `label`, `avatar` and `elevated` (ActionChip.elevated).
// `choice_chip`: `label`, `selected`, and both of ChoiceChip.elevated.
// `input_chip`: `label` and `selected` of a chip with `onSelected`, `avatar`
// not selected (`enabled`) and selected, and `delete` with `onDeleted`.
// Disabled, a chip has no `onPressed` or `onSelected`; the InputChip has
// `isEnabled` false, which keeps its delete icon.

import 'package:material_ui/material_ui.dart';

import '../scene.dart';
import 'filter_chip.dart';

const Size _size = Size(160, 80);
const Widget _label = Text(chipLabel);
const Widget _album = Icon(Icons.album);

final List<Scene> chipScenes = <Scene>[
  Scene(
    id: 'chip/label',
    size: _size,
    states: const <String>['enabled'],
    parts: chipParts(),
    builder: (SceneContext context) =>
        const Chip(key: targetKey, label: _label),
  ),
  Scene(
    id: 'chip/avatar',
    size: _size,
    states: const <String>['enabled'],
    parts: chipParts(avatar: true),
    builder: (SceneContext context) =>
        const Chip(key: targetKey, label: _label, avatar: _album),
  ),
  Scene(
    id: 'chip/delete',
    size: _size,
    states: const <String>['enabled'],
    parts: chipParts(deleteIcon: true, deleteGlyph: Icons.cancel),
    builder: (SceneContext context) =>
        Chip(key: targetKey, label: _label, onDeleted: () {}),
  ),
  Scene(
    id: 'chip/delete_button',
    size: _size,
    states: const <String>['hovered', 'focused', 'pressed-0150'],
    parts: chipParts(deleteIcon: true, deleteGlyph: Icons.cancel),
    target: chipDeleteIcon(Icons.cancel),
    focusTarget: chipDeleteButton(Icons.cancel),
    builder: (SceneContext context) => Chip(
      key: targetKey,
      label: _label,
      deleteButtonTooltipMessage: '',
      onDeleted: () {},
    ),
  ),
];

final List<Scene> actionChipScenes = <Scene>[
  Scene(
    id: 'action_chip/label',
    size: _size,
    states: chipStates,
    parts: chipParts(),
    builder: (SceneContext context) => ActionChip(
      key: targetKey,
      label: _label,
      onPressed: context.disabled ? null : () {},
    ),
  ),
  Scene(
    id: 'action_chip/avatar',
    size: _size,
    states: const <String>['enabled', 'disabled'],
    parts: chipParts(avatar: true),
    builder: (SceneContext context) => ActionChip(
      key: targetKey,
      label: _label,
      avatar: _album,
      onPressed: context.disabled ? null : () {},
    ),
  ),
  Scene(
    id: 'action_chip/elevated',
    size: _size,
    states: chipStates,
    parts: chipParts(),
    builder: (SceneContext context) => ActionChip.elevated(
      key: targetKey,
      label: _label,
      onPressed: context.disabled ? null : () {},
    ),
  ),
];

Scene _choice(String name, {required bool selected, bool elevated = false}) =>
    Scene(
      id: 'choice_chip/$name',
      size: _size,
      states: chipStates,
      parts: chipParts(checkmark: selected ? chipCheckmark : null),
      builder: (SceneContext context) {
        final ValueChanged<bool>? onSelected = context.disabled
            ? null
            : (bool value) {};
        return elevated
            ? ChoiceChip.elevated(
                key: targetKey,
                label: _label,
                selected: selected,
                onSelected: onSelected,
              )
            : ChoiceChip(
                key: targetKey,
                label: _label,
                selected: selected,
                onSelected: onSelected,
              );
      },
    );

final List<Scene> choiceChipScenes = <Scene>[
  _choice('label', selected: false),
  _choice('selected', selected: true),
  _choice('elevated', selected: false, elevated: true),
  _choice('elevated_selected', selected: true, elevated: true),
];

Widget _inputChip(
  SceneContext context, {
  bool selected = false,
  bool avatar = false,
  bool deletable = false,
}) => InputChip(
  key: targetKey,
  label: _label,
  selected: selected,
  isEnabled: !context.disabled,
  avatar: avatar ? _album : null,
  onSelected: (bool value) {},
  onDeleted: deletable ? () {} : null,
);

final List<Scene> inputChipScenes = <Scene>[
  Scene(
    id: 'input_chip/label',
    size: _size,
    states: chipStates,
    parts: chipParts(),
    builder: _inputChip,
  ),
  Scene(
    id: 'input_chip/selected',
    size: _size,
    states: chipStates,
    parts: chipParts(checkmark: chipCheckmark),
    builder: (SceneContext context) => _inputChip(context, selected: true),
  ),
  Scene(
    id: 'input_chip/avatar',
    size: _size,
    states: const <String>['enabled', 'selected'],
    parts: chipParts(
      avatar: true,
      checkmark: chipCheckmark.only(const <String>{'selected'}),
    ),
    builder: (SceneContext context) =>
        _inputChip(context, selected: context.selected, avatar: true),
  ),
  Scene(
    id: 'input_chip/delete',
    size: _size,
    states: const <String>['enabled', 'selected', 'disabled'],
    parts: chipParts(
      checkmark: chipCheckmark.only(const <String>{'selected'}),
      deleteIcon: true,
    ),
    builder: (SceneContext context) =>
        _inputChip(context, selected: context.selected, deletable: true),
  ),
];
