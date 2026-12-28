// The counterpart of examples/gallery/pages/StepperPage.qml.
//
// Stepper: a vertical one to walk through, whose steps show what they are; the states of a step; a
// horizontal one with labels; and one with controls of its own.
//
// The horizontal stepper has a height here, which the source needs for the scroller below its
// header.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class StepperPage extends StatefulWidget {
  const StepperPage({super.key});

  @override
  State<StepperPage> createState() => _StepperPageState();
}

class _StepperPageState extends State<StepperPage> {
  int _walk = 0;
  int _row = 0;
  int _own = 0;

  StepState _stateOf(int index) => index < _walk
      ? StepState.complete
      : index == _walk
      ? StepState.editing
      : StepState.indexed;

  static Widget _start(Widget child) =>
      Align(alignment: AlignmentDirectional.centerStart, child: child);

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      sideMargin: 0,
      spacing: 0,
      children: <Widget>[
        const SectionTitle(
          'Vertical',
          topMargin: 0,
          sideMargin: 16,
          titleSmall: true,
        ),
        Stepper(
          physics: const ClampingScrollPhysics(),
          currentStep: _walk,
          onStepTapped: (int step) => setState(() => _walk = step),
          onStepContinue: _walk < 2 ? () => setState(() => _walk += 1) : null,
          onStepCancel: _walk > 0 ? () => setState(() => _walk -= 1) : null,
          steps: <Step>[
            Step(
              title: const Text('Address'),
              subtitle: const Text('Where it goes'),
              isActive: _walk >= 0,
              state: _stateOf(0),
              content: const TextField(
                decoration: InputDecoration(labelText: 'Street'),
              ),
            ),
            Step(
              title: const Text('Delivery'),
              isActive: _walk >= 1,
              state: _stateOf(1),
              content: _start(const PageText('It is brought to the door.')),
            ),
            Step(
              title: const Text('Summary'),
              isActive: _walk >= 2,
              state: _stateOf(2),
              content: _start(const PageText('Everything is there.')),
            ),
          ],
        ),
        const SectionTitle('States', sideMargin: 16, titleSmall: true),
        Stepper(
          physics: const ClampingScrollPhysics(),
          currentStep: 1,
          controlsBuilder: (BuildContext context, ControlsDetails details) =>
              const SizedBox.shrink(),
          steps: <Step>[
            const Step(
              title: Text('Complete'),
              state: StepState.complete,
              isActive: true,
              content: SizedBox.shrink(),
            ),
            Step(
              title: const Text('Editing'),
              state: StepState.editing,
              isActive: true,
              content: _start(const PageText('The current step')),
            ),
            const Step(title: Text('Indexed'), content: SizedBox.shrink()),
            const Step(
              title: Text('Error'),
              subtitle: Text('Something is missing'),
              state: StepState.error,
              content: SizedBox.shrink(),
            ),
            const Step(
              title: Text('Disabled'),
              state: StepState.disabled,
              content: SizedBox.shrink(),
            ),
          ],
        ),
        const SectionTitle('Horizontal', sideMargin: 16, titleSmall: true),
        SizedBox(
          height: 312,
          child: Stepper(
            type: StepperType.horizontal,
            currentStep: _row,
            onStepTapped: (int step) => setState(() => _row = step),
            onStepContinue: _row < 2 ? () => setState(() => _row += 1) : null,
            onStepCancel: _row > 0 ? () => setState(() => _row -= 1) : null,
            steps: <Step>[
              Step(
                title: const Text('A'),
                label: const Text('Begin'),
                isActive: _row >= 0,
                content: const PageText('The first content'),
              ),
              Step(
                title: const Text('B'),
                isActive: _row >= 1,
                content: Container(
                  height: 96,
                  color: Theme.of(context).colorScheme.primaryContainer,
                ),
              ),
              Step(
                title: const Text('C'),
                label: const Text('End'),
                isActive: _row >= 2,
                content: const PageText('The last content'),
              ),
            ],
          ),
        ),
        const SectionTitle('Own controls', sideMargin: 16, titleSmall: true),
        Stepper(
          physics: const ClampingScrollPhysics(),
          currentStep: _own,
          onStepTapped: (int step) => setState(() => _own = step),
          onStepContinue: () => setState(() => _own = (_own + 1) % 2),
          controlsBuilder: (BuildContext context, ControlsDetails details) =>
              Padding(
                padding: const EdgeInsets.only(top: 8),
                child: _start(
                  FilledButton(
                    onPressed: details.onStepContinue,
                    child: Text(
                      details.stepIndex == 1 ? 'From the start' : 'Next',
                    ),
                  ),
                ),
              ),
          steps: <Step>[
            Step(
              title: const Text('First'),
              content: _start(const PageText('A button instead of two')),
            ),
            Step(
              title: const Text('Second'),
              content: _start(const PageText('And back again')),
            ),
          ],
        ),
      ],
    );
  }
}
