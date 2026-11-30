# ANGLE macOS libraries

Vendored ANGLE runtime libraries for the macOS GLES3 build.

The dylibs in `lib/` were copied from `~/workspace/angle/out/Release/`. The set includes `libEGL.dylib`, `libGLESv2.dylib`, the Dawn/WebGPU support libraries required by `libGLESv2.dylib` (including `libdawn_proc.dylib`), Vulkan/SwiftShader support libraries, and ANGLE support libraries. Test-only dEQP libraries, the capture variant, and the Vulkan validation layer were not copied.
