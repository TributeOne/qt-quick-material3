// Stepper with Step (lib/src/stepper.dart:212).
//
// `vertical` is the whole of one with a step in every state, of which the
// second is the current one; `content` is the box of its content, 40 high,
// `continue_button` and `cancel_button` the Materials of the two buttons.
// The circle of the error is a triangle, which is no part. The press is on the
// third step. The list takes no drags there: the part is no scroller itself, and
// a list that takes them holds a press back for 100 ms (kPressTimeout).
//
// `horizontal` has three steps, the first complete; `header` is its Material.
// `horizontal_labels` has labels below the icons. `moving` is a vertical one
// 100 ms after the current step went from the first to the second.

import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';

import '../scene.dart';

const Key _contentKey = ValueKey<String>('stepper content');
const Key _lastContentKey = ValueKey<String>('stepper last content');

/// The circle of the n-th step that has one.
Finder _circle(int index) => find.byType(AnimatedContainer).at(index);

/// The Material of a button; a vertical stepper has the two for every step, of
/// which those of the current one are seen.
Finder _buttonMaterial(String label, [int step = 0]) =>
    materialOf(find.widgetWithText(TextButton, label).at(step)).first;

Widget _content({Key? key, double height = 40}) =>
    SizedBox(key: key, width: double.infinity, height: height);

Widget _vertical() => Stepper(
  key: targetKey,
  physics: const NeverScrollableScrollPhysics(),
  currentStep: 1,
  onStepTapped: (int step) {},
  onStepContinue: () {},
  onStepCancel: () {},
  steps: <Step>[
    Step(
      title: const Text('Complete'),
      subtitle: const Text('Supporting text'),
      state: StepState.complete,
      isActive: true,
      content: _content(),
    ),
    Step(
      title: const Text('Editing'),
      state: StepState.editing,
      isActive: true,
      content: _content(key: _contentKey),
    ),
    Step(title: const Text('Indexed'), content: _content()),
    Step(
      title: const Text('Error'),
      subtitle: const Text('Wrong text'),
      state: StepState.error,
      content: _content(),
    ),
    Step(
      title: const Text('Disabled'),
      subtitle: const Text('No text'),
      state: StepState.disabled,
      content: _content(),
    ),
  ],
);

Widget _horizontal({bool labels = false, bool enabled = true}) => Stepper(
  key: targetKey,
  type: StepperType.horizontal,
  onStepTapped: (int step) {},
  onStepContinue: enabled ? () {} : null,
  onStepCancel: enabled ? () {} : null,
  steps: <Step>[
    Step(
      title: const Text('First'),
      subtitle: labels ? null : const Text('Sub'),
      label: labels ? const Text('Label') : null,
      state: StepState.complete,
      isActive: true,
      content: _content(key: _contentKey),
    ),
    Step(title: const Text('Second'), content: _content()),
    Step(
      title: const Text('Third'),
      label: labels ? const Text('Last') : null,
      state: StepState.error,
      content: _content(),
    ),
  ],
);

/// A vertical stepper that goes to its second step right after its first
/// frame.
class _Moving extends StatefulWidget {
  const _Moving();

  @override
  State<_Moving> createState() => _MovingState();
}

class _MovingState extends State<_Moving> {
  int _step = 0;

  @override
  Widget build(BuildContext context) => AtStart(
    onStart: (BuildContext context) => setState(() => _step = 1),
    child: Stepper(
      key: targetKey,
      currentStep: _step,
      onStepContinue: () {},
      onStepCancel: () {},
      steps: <Step>[
        Step(title: const Text('First'), isActive: true, content: _content()),
        Step(
          title: const Text('Second'),
          isActive: _step == 1,
          content: _content(key: _lastContentKey, height: 80),
        ),
      ],
    ),
  );
}

final List<Scene> stepperScenes = <Scene>[
  Scene(
    id: 'stepper/vertical',
    size: const Size(360, 496),
    alignment: Alignment.topCenter,
    states: const <String>['enabled', 'pressed-0150'],
    pressAt: const Offset(180, 300),
    parts: <Part>[
      Part.surface('container', find.byKey(targetKey)),
      Part.surface('circle_0', _circle(0)),
      Part.surface('circle_1', _circle(1)),
      Part.surface('circle_2', _circle(2)),
      Part.surface('circle_4', _circle(3)),
      Part.icon('check', find.byIcon(Icons.check)),
      Part.icon('edit', find.byIcon(Icons.edit)),
      Part.text('number', find.text('3')),
      Part.text('error', find.text('!')),
      Part.text('title_0', find.text('Complete')),
      Part.text('subtitle_0', find.text('Supporting text')),
      Part.text('title_1', find.text('Editing')),
      Part.text('title_2', find.text('Indexed')),
      Part.text('title_3', find.text('Error')),
      Part.text('subtitle_3', find.text('Wrong text')),
      Part.text('title_4', find.text('Disabled')),
      Part.surface('content', find.byKey(_contentKey)),
      Part.surface('continue_button', _buttonMaterial('Continue', 1)),
      Part.surface('cancel_button', _buttonMaterial('Cancel', 1)),
      Part.text('continue_text', find.text('Continue').at(1)),
      Part.text('cancel_text', find.text('Cancel').at(1)),
    ],
    builder: (SceneContext context) => _vertical(),
  ),
  Scene(
    id: 'stepper/horizontal',
    size: const Size(420, 232),
    states: const <String>['enabled', 'pressed-0150', 'disabled'],
    pressAt: const Offset(210, 36),
    parts: <Part>[
      Part.surface(
        'header',
        inside(find.byKey(targetKey), find.byType(Material)).first,
      ),
      Part.surface('circle_0', _circle(0)),
      Part.surface('circle_1', _circle(1)),
      Part.icon('check', find.byIcon(Icons.check)),
      Part.text('number', find.text('2')),
      Part.text('error', find.text('!')),
      Part.text('title_0', find.text('First')),
      Part.text('subtitle_0', find.text('Sub')),
      Part.text('title_1', find.text('Second')),
      Part.text('title_2', find.text('Third')),
      Part.surface('content', find.byKey(_contentKey)),
      Part.surface('continue_button', _buttonMaterial('Continue')),
      Part.surface('cancel_button', _buttonMaterial('Cancel')),
      Part.text('continue_text', find.text('Continue')),
      Part.text('cancel_text', find.text('Cancel')),
    ],
    builder: (SceneContext context) => _horizontal(enabled: !context.disabled),
  ),
  Scene(
    id: 'stepper/horizontal_labels',
    size: const Size(420, 264),
    parts: <Part>[
      Part.surface(
        'header',
        inside(find.byKey(targetKey), find.byType(Material)).first,
      ),
      Part.surface('circle_0', _circle(0)),
      Part.surface('circle_1', _circle(1)),
      Part.text('error', find.text('!')),
      Part.text('label_0', find.text('Label')),
      Part.text('label_2', find.text('Last')),
      Part.text('title_0', find.text('First')),
      Part.text('title_1', find.text('Second')),
      Part.text('title_2', find.text('Third')),
      Part.surface('content', find.byKey(_contentKey)),
    ],
    builder: (SceneContext context) => _horizontal(labels: true),
  ),
  Scene(
    id: 'stepper/moving',
    size: const Size(360, 340),
    alignment: Alignment.topCenter,
    states: const <String>['opening-0100'],
    themes: const <String>['light'],
    parts: <Part>[
      Part.surface('container', find.byKey(targetKey)),
      Part.surface('circle_0', _circle(0)),
      Part.surface('circle_1', _circle(1)),
      Part.text('title_0', find.text('First')),
      Part.text('title_1', find.text('Second')),
      Part.surface('content', find.byKey(_lastContentKey)),
    ],
    builder: (SceneContext context) => const _Moving(),
  ),
];
