# New Tracker

A minimal macOS tracker UI prototype using Clay 0.14, SDL2, and the GLES3 renderer copied from `~/workspace/bowling/clayton/clay_renderer_gles3.h` into `src/clay_renderer_gles3.h`.

The screen is split in half: a static hood with pattern/BPM/octave/cursor chips, and a wide note grid below it that scrolls both vertically and horizontally. The grid uses bowling-style unit frames: fixed-width track cells with note and effect sub-boxes, rather than text-character columns.

Third-party code is vendored under `third_party/`, following the same layout style as `~/workspace/turbo-tracker`: app code in `src/`, vendored libraries in `third_party/<library>/`, and build outputs under `build/macos/`.

## Build and run

```sh
make run
```

Or build first, then run the binary:

```sh
make native
./build/macos/bin/hello-clay
```

Press Esc or close the window to quit. Arrow keys move the grid cursor, Page Up/Page Down jump by 16 rows, Home/End jump to the first/last row, dragging scrolls the grid in both directions, the mouse wheel scrolls vertically, and Shift+wheel scrolls sideways.

## Emscripten build

The web build follows the same setup as `../bowling`: a `Makefile.emscripten` using `em++` with the SDL2 port and WebGL2, a shell page in `wasm/`, and output in `build/emscripten/www`.

Activate the emsdk environment, then build and serve:

```sh
cd ../emsdk && source ./emsdk_env.sh && cd -
make -f Makefile.emscripten test
```

Then open `http://localhost:8000`. Like turbo-tracker, the landing page is a catalog: `catalog/navigation.xml` defines the sidebar navigation, `catalog/index.html` renders it, and examples load into the frame from `app.html`. The build also produces `build/emscripten/new-tracker.zip`.

## Requirements

- macOS with Xcode command line tools
- SDL2 discoverable through `pkg-config`:

```sh
brew install sdl2 pkg-config
```

The app loads a system TTF font through `stb_truetype` for text rendering. It tries Arial first, then Helvetica/SFNS fallbacks.

## Layout

- `src/main.cpp` — SDL2 window/context setup, Clay layout, text measurement/rendering glue
- `src/gl_header.h` — macOS ANGLE/GLES3 headers and `GLSL_VERSION`
- `src/clay_renderer_gles3.h` — copied bowling GLES3 renderer
- `third_party/clay/` — Clay 0.14 single-header library
- `third_party/stb/` — `stb_truetype.h` for font atlas baking
- `third_party/angle/include/` — ANGLE GLES3/EGL headers
- `third_party/gles4mac/lib/` — ANGLE macOS dylibs used for the GLES3 context
