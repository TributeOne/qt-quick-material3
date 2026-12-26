// The counterpart of examples/gallery/pages/LoadingIndicatorPage.qml.
//
// LoadingIndicator, the loading indicator of Material 3 Expressive: indeterminate and with a
// few values, on its own and contained, larger, with other shapes, and with the value of a
// slider.
//
// The original's widget of the same name with its defaults
// (generated/loading_indicator_defaults_m3e.g.dart), and LoadingIndicator.contained, which
// the Qt side has as contained. The Qt side's indeterminate is the original's value null,
// and its size the original's constraints.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class LoadingIndicatorPage extends StatefulWidget {
  const LoadingIndicatorPage({super.key});

  static const List<double> values = <double>[0, 0.25, 0.5, 1];

  @override
  State<LoadingIndicatorPage> createState() => _LoadingIndicatorPageState();
}

class _LoadingIndicatorPageState extends State<LoadingIndicatorPage> {
  double _value = 0.4;

  @override
  Widget build(BuildContext context) {
    return PageColumn(
      spacing: 12,
      children: <Widget>[
        const PageText('indeterminate'),
        const LoadingIndicator(),
        const SectionTitle('contained, indeterminate'),
        const LoadingIndicator.contained(),
        const SectionTitle('with a value: 0, 0.25, 0.5, 1'),
        Row(
          spacing: 24,
          children: <Widget>[
            for (final double value in LoadingIndicatorPage.values)
              LoadingIndicator(value: value),
          ],
        ),
        const SectionTitle('contained, with a value: 0, 0.25, 0.5, 1'),
        Row(
          spacing: 24,
          children: <Widget>[
            for (final double value in LoadingIndicatorPage.values)
              LoadingIndicator.contained(value: value),
          ],
        ),
        const SectionTitle('96 by 96, indeterminate'),
        const LoadingIndicator(
          constraints: BoxConstraints.tightFor(width: 96, height: 96),
        ),
        const SectionTitle('other shapes: triangle, square, heart'),
        LoadingIndicator(
          polygons: <RoundedPolygon>[
            MaterialShapes.triangle,
            MaterialShapes.square,
            MaterialShapes.heart,
          ],
        ),
        const SectionTitle('the value of the slider'),
        Slider(
          value: _value,
          onChanged: (double value) => setState(() => _value = value),
        ),
        LoadingIndicator.contained(value: _value),
      ],
    );
  }
}
