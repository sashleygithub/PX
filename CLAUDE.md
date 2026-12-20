# PX

A photo editor for fine-art landscape photography, in C++20 and Qt 6 Widgets, for the
Mac, Linux and Windows. It takes a Nikon raw file to the print: color calibration from
a ColorChecker shot, subtle tone and color adjustments, brush-painted masks,
retouching, and sharpening. The plan: docs/plan.html, also at
https://claude.ai/artifact/QaG2jLzAwbmfuccdSqTdBP (slug bee6fefd-31b5-46c5-9022-b5c3d684469a).

Sibling project: TX (`~/TX-Qt`, `sashleygithub/TX-Qt`). PX follows the same habits.

## The photographer's rules

- Subtlety is the point. A good print should not look edited. Over-correction (too
  sharp, too contrasty, too saturated, too dramatic) is the failure to design against:
  slider ranges centered on small changes, fine steps, an Amount on every adjustment,
  before/after toggles, modest defaults.
- Masks are painted by hand: a soft brush to select the sky, then a hard brush with a
  narrow feather to blot out spill into the hills. Automatic selection tools leave
  artifacts; they are secondary.
- True color comes from a ColorChecker Passport shot taken in the same light.

## Rules

- Develop on the Mac, rebuild on Linux and Windows: no Mac-only constructs outside
  `src/platform/`.
- Layers: `engine` (QtCore only: pixel buffers, color math, raw decoding, filters)
  ← `model` (QtCore: the document and its recipe) ← `render` (QtGui) ← `ui` (Widgets).
  A layer never includes from a layer to its right.
- Pixels are 32-bit float, linear light, linear ProPhoto RGB, while processing.
- Non-destructive: the raw file is never changed; a document is a recipe of steps
  over it, each reopenable.
- Uses nothing newer than Qt 6.4.
- Machine-specific paths never go in the repo's `.vscode`; they live in VS Code User settings.
- Keyboard shortcuts: Ctrl in Qt code means Command on the Mac.
- Dialogs: a choice between two things uses radio buttons, not a pop-up menu, wherever
  there is room for them.
- Releases: a published release is never changed. Fixes go out as a new version.

## Working with the user

- The user knows classic C and Objective-C well and is relearning C++. Keep the C++
  plain (no template tricks); when a C++ or Qt idiom first appears, explain it briefly
  in a comment, by comparison with C or Objective-C.
- Build in the order of the plan's phases; the user may reorder or add features.
- The user is the judge of how an image looks: ask them to compare results with
  Photoshop or Lightroom rather than declaring an algorithm correct.

## Building

PX's only outside libraries are LibRaw and Little CMS (`brew install libraw
little-cms2`; apt `libraw-dev liblcms2-dev`; vcpkg `libraw lcms` on Windows). Don't
add others without asking: TIFF, metadata and image algorithms are written in PX.

    cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=<Qt>/6.12.1/<macos|gcc_64>
    cmake --build build && ctest --test-dir build

On this Mac, CMake and Ninja are not on the PATH: they are in `~/Qt/Tools/CMake/
CMake.app/Contents/bin/` and `~/Qt/Tools/Ninja/` (pass `-DCMAKE_MAKE_PROGRAM`). The
layers are four static libraries (`pxengine`, `pxmodel`, `pxrender`, `pxui`), each
linking only its own Qt module; the `check_layers` test fails if a file includes from
a layer to its right. CI (`.github/workflows/build.yml`) builds and tests on all three
systems.
