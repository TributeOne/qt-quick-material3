# 0008. The shadow is the one of the renderer that draws the reference images

Status: accepted (2026-12-11), to be revisited after a comparison on a device

## Context

The source's Material asks the engine for the shadow of a surface at an elevation
(`Canvas.drawShadow`). What that shadow looks like is not in the Material library: it is
the engine's. The engine has two renderers, and they draw it differently.

- Skia draws two layers for a directional light: a faint ambient shadow around the
  surface and a spot shadow below it, each with a soft edge.
- Impeller, which draws an app on a device, draws one blurred layer.

The reference images of this project are made by `flutter test`, which runs the engine
with Skia's software renderer (`tools/golden/README.md`, "Renderer"). They are made with
shadows switched on.

Measured, the original against itself in both renderers, with the reference generator at
the pinned version of the framework (`tools/golden/generate.sh --impeller`), on the scene
`elevation/levels`: the sizes are equal. In the light theme the two renderers differ in
0.01 % of the pixels at the elevation 1, 0.02 % at 3, 0.94 % at 6, 1.92 % at 8 and 3.23 %
at 12, with a largest channel distance of 13 to 18 and a mean of 0.4 to 1.5 of 255. In
the dark theme no pixel differs. To the eye the two are equal; Impeller's shadow is
slightly stronger close below the surface.

## Decision

- `ElevationShadow` ports Skia's model, the ambient and the spot shadow of a directional
  light, because that is the one the port can be checked against: the reference images
  show it.
- The numbers of the model stand in `src/material3/shadow/physicalshadow.h` and
  `physicalshadow.cpp`, each with its file and line in the engine or in Skia at the
  revision in `cmake/SourcePin.cmake`. The shader `elevationshadow.frag` gets the colors,
  the ramps and the offset of the two layers from there as uniforms.
- One thing is written twice: the five coefficients of the polynomial of the soft edge
  (`PhysicalShadow::falloff` and `falloff` in the shader), because a shader cannot include
  the C++ header. The test `shadow/elevationshadow` holds the two together: it compares
  every pixel the shader draws with the C++ model.
- The tolerance of the shadow scenes in the image comparison is graded by elevation and
  is never tighter than the original against itself, the numbers above.

## Consequences

- On a device the original is drawn by Impeller, so an app of this project and the same
  app in the original may differ in their shadows by about what the two renderers differ
  by.
- After a comparison on a device the question is asked again: stay with this model, or
  port Impeller's.
- Moving the pin means reading the engine's and Skia's files again at the new revisions.
