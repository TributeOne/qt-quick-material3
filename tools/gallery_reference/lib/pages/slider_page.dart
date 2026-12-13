// The counterpart of examples/gallery/pages/SliderPage.qml.
//
// Slider. Continuous: one slider with two texts, the value as it follows every move and the
// last value, which an app that seeks in a song would use. Discrete: ten steps with their
// tick marks and a label, which shows above the thumb; a hundred steps, too close for tick
// marks. Disabled: one of each. Secondary track: a place in a song with what is buffered.
// From right to left: the range runs the other way. The page scrolls: a finger that goes up
// or down on a slider scrolls it.
//
// The Qt page's names for assistive technology are semantics labels here. The sliders have
// the look of 2023, the original's default.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class SliderPage extends StatefulWidget {
  const SliderPage({super.key});

  @override
  State<SliderPage> createState() => _SliderPageState();
}

class _SliderPageState extends State<SliderPage> {
  double _continuous = 40;
  double _last = 40;
  double _tenSteps = 30;
  double _hundredSteps = 57;
  double _place = 20;
  double _mirrored = 30;

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      spacing: 0,
      children: <Widget>[
        const SectionTitle('Continuous', topMargin: 0, titleSmall: true),
        _named(
          'Continuous',
          Slider(
            max: 100,
            value: _continuous,
            onChanged: (double value) => setState(() => _continuous = value),
            onChangeEnd: (double value) => setState(() => _last = value),
          ),
        ),
        PageText('Every value: ${_continuous.round()}'),
        PageText('Last value: ${_last.round()}'),
        const SectionTitle('Discrete', topMargin: 16, titleSmall: true),
        const PageText('Ten steps'),
        _named(
          'Ten steps',
          Slider(
            max: 100,
            divisions: 10,
            value: _tenSteps,
            label: '${_tenSteps.round()}',
            onChanged: (double value) => setState(() => _tenSteps = value),
          ),
        ),
        const PageText('A hundred steps'),
        _named(
          'A hundred steps',
          Slider(
            max: 100,
            divisions: 100,
            value: _hundredSteps,
            label: '${_hundredSteps.round()}',
            onChanged: (double value) => setState(() => _hundredSteps = value),
          ),
        ),
        const SectionTitle('Disabled', topMargin: 16, titleSmall: true),
        _named('Disabled', const Slider(max: 100, value: 40, onChanged: null)),
        _named(
          'Disabled, ten steps',
          const Slider(max: 100, divisions: 10, value: 40, onChanged: null),
        ),
        const SectionTitle('Secondary track', topMargin: 16, titleSmall: true),
        _named(
          'Secondary track',
          Slider(
            max: 100,
            value: _place,
            secondaryTrackValue: 70,
            onChanged: (double value) => setState(() => _place = value),
          ),
        ),
        const SectionTitle(
          'From right to left',
          topMargin: 16,
          titleSmall: true,
        ),
        Directionality(
          textDirection: TextDirection.rtl,
          child: _named(
            'From right to left',
            Slider(
              max: 100,
              divisions: 10,
              value: _mirrored,
              label: '${_mirrored.round()}',
              onChanged: (double value) => setState(() => _mirrored = value),
            ),
          ),
        ),
      ],
    );
  }

  static Widget _named(String name, Widget slider) =>
      Semantics(label: name, child: slider);
}
