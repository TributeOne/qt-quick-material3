# pipelines

Lists the ways of drawing that the style needs, as Metal tells them apart. The first time a
window draws something in a new way, Metal builds a pipeline for it, from the source of the
shaders and in the middle of that picture. The system keeps what it has built, so it happens
once on a device: at the first press, the first dialog, the first menu. This tool finds every
such kind, so that none of them stays unknown.

The style's `ShaderWarmup` draws every kind once with the first picture of a window. The tool
draws it first, alone in a window, and takes its kinds away from what the scenes and the pages
draw: whatever is left is missing in `src/material3/warmup/ShaderWays.qml` and is reported with
the first scene that draws it. What is left out there on purpose stands in `exceptions.txt`, with
the reason. The tool also fails when `ShaderWarmup` changes a pixel of a white or a black window.

For the Mac that builds. The program draws with Metal and shows no window; a run takes about
two minutes.

## Build and run

A build from the repository root includes it (`-DMATERIAL3_BUILD_PIPELINES`, on when the
repository is built on its own); with the gallery in the same build
(`MATERIAL3_BUILD_EXAMPLES`) it walks through the gallery's pages as well.

```sh
cmake --build build --target material3_pipelines
build/tools/pipelines/material3_pipelines --out kinds.md
build/tools/pipelines/material3_pipelines --only 'checkbox/*'
build/tools/pipelines/material3_pipelines --only 'gallery: Menu'
```

| Option | Meaning |
|---|---|
| `--only <glob>` | only the scenes (`<component>/<scene>`) and the pages (`gallery: <title>`) that match; one that matches nothing is an error |
| `--index <file>` | the list of the scenes; `tools/golden/reference/index.json` otherwise |
| `--samples <n>` | the samples of the window: 1 as Qt's own default, 4 for an app that asks for them |
| `--out <file>` | where the list goes; on the terminal otherwise |
| `--pictures <dir>` | a small picture of each state and of each control of a page, to see that the tool draws what it should |

It ends with 0 when everything was drawn, with 1 when a scene or a page failed, anything printed
a warning, `ShaderWarmup` misses a kind or a scene was left out (below), and with 2 when it could
not start; `--only` with nothing to draw is an argument that is wrong, so it ends with 2 before
the first picture. The last line gives the number of the scenes and pages, each state, platform
and theme counted, apart from the basic pictures that come before them. Text has gray edges on iOS when an app
asks for them (`examples/gallery/main.cpp`) and edges in the stripes of a pixel otherwise, and
each is a kind of its own: run it a second time with `QSG_DISTANCEFIELD_ANTIALIASING=gray`.

The self-test runs the program on a scene and a page and shows no window:
`ctest --test-dir build -R material3_pipelines`.

## What it draws

- Every scene of `tools/compare/scenes`, in every state, for every platform and
  both themes that `tools/golden/reference/index.json` lists, up to the time point of the
  state and then until everything has come to rest: the end of a fade is drawn too.
  A scene that is only in one of the two is not drawn, is named and makes the run end with 1:
  a file that the index does not list, and an entry of the index without a file. With `--only`
  it does so for those that match. A file whose name starts with a capital letter is a helper
  and no scene (`tools/compare/README.md`, "Write a scene").
- Every page of the gallery, for macOS and iOS: opened from the start page with the page
  stack's movement, then each control that is there hovered, focused and pressed, text typed
  and selected, the popup that came up and the first control in it; before that the page pulled
  down.

Each scene and each page has a window of its own. Qt keeps the pipelines of a window while the
window lives, so every one of them asks for all it needs, and the list says for each kind which
parts draw it and whether it is there from their first picture on.

## How it tells them apart

`src/pipelinelog.mm` puts itself in front of three public methods of Metal's objects
(`newLibraryWithSource:options:error:`, `newFunctionWithName:`,
`newRenderPipelineStateWithDescriptor:error:`) with the functions of the Objective-C runtime. A
kind is what makes a pipeline another one for Metal: the sources of the two shaders, the
description of the vertices, the blending, the formats of color, depth and stencil, the
samples. A shader gets its name from the file in Qt's or the style's resources that holds its
source; "(batched)" is Qt's second version of a vertex shader, for several items in one go.

What Qt counts as a pipeline of its own and Metal does not (the test of the depth, the clip to
an upright rectangle, the strip or the list of triangles) does not make a kind.

## What it does not see

- What an app draws itself: its images, its effects, its own formats.
- A window with another format than 8 bits for each color (`BGRA8`), which an app can ask for.
- Another GPU's needs: the list is the same for every GPU of Apple as far as Metal's interface
  goes; whether a system builds more behind it cannot be seen.
- What neither a scene nor a page of the gallery shows. A new part belongs into both
  (`CONTRIBUTING.md`).
- Delays that Qt takes from the wall clock, a tooltip's and press and hold: they do not pass
  here.
- What has been built before: the times are those of this run, on a system that mostly knows
  the pipelines. They say what a kind costs then, not what it costs the first time.
