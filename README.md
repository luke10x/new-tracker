# Hello Clay

A minimal macOS hello-world using Clay 0.14, SDL2, and the GLES3 renderer copied from `~/workspace/bowling/clayton/clay_renderer_gles3.h` into `src/clay_renderer_gles3.h`.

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

Press Esc or close the window to quit.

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
