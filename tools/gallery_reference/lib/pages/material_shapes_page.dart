// The counterpart of examples/gallery/pages/MaterialShapesPage.qml.
//
// MaterialShape with the shapes of MaterialShapes, the shapes of Material 3 Expressive: all
// 35 of them, one on its way to another by a slider, and one in an item that is wider than
// high, as a square and squashed.
//
// The original has no widget of that name: the Qt side's MaterialShape is what the original
// draws for a ShapeDecoration with a color and a MaterialShapeBorder
// (material_shape_border.dart), and its way between two shapes is the original's border
// between two such borders, ShapeBorder.lerp.

import 'package:material_ui/material_ui.dart';

import '../section.dart';

class MaterialShapesPage extends StatefulWidget {
  const MaterialShapesPage({super.key});

  @override
  State<MaterialShapesPage> createState() => _MaterialShapesPageState();
}

class _MaterialShapesPageState extends State<MaterialShapesPage> {
  double _progress = 0.5;

  static Widget _shape(
    ShapeBorder shape,
    Color color, {
    double width = 48,
    double height = 48,
  }) {
    return SizedBox(
      width: width,
      height: height,
      child: DecoratedBox(
        decoration: ShapeDecoration(color: color, shape: shape),
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    final ColorScheme scheme = Theme.of(context).colorScheme;
    return PageColumn(
      spacing: 12,
      children: <Widget>[
        const PageText('the shapes'),
        Wrap(
          spacing: 12,
          runSpacing: 12,
          children: <Widget>[
            for (final RoundedPolygon polygon in MaterialShapes.all)
              _shape(MaterialShapeBorder(shape: polygon), scheme.primary),
          ],
        ),
        const SectionTitle(
          'from the cookie of nine sides to the heart, by the slider',
        ),
        Slider(
          value: _progress,
          onChanged: (double value) => setState(() => _progress = value),
        ),
        _shape(
          ShapeBorder.lerp(
            MaterialShapeBorder(shape: MaterialShapes.cookie9Sided),
            MaterialShapeBorder(shape: MaterialShapes.heart),
            _progress,
          )!,
          scheme.tertiary,
          width: 96,
          height: 96,
        ),
        const SectionTitle('160 by 64: squash 0, 0.5, 1'),
        for (final double squash in const <double>[0, 0.5, 1])
          _shape(
            MaterialShapeBorder(
              shape: MaterialShapes.clover4Leaf,
              squash: squash,
            ),
            scheme.secondaryContainer,
            width: 160,
            height: 64,
          ),
      ],
    );
  }
}
