# Examples

Each example is a small WebGL/Clay program that the catalog can load.

To add one:

1. Create `examples/<name>/main.cpp`.
2. Optionally add `examples/<name>/README.md` as its guide.
3. Add a node to `catalog/navigation.xml`:

```xml
<node title="My example" href="./examples/<name>.html"
      source="./examples/<name>/README.md" />
```

`make -f Makefile.emscripten main` builds every `examples/*/main.cpp` to
`build/emscripten/www/examples/<name>.html`, using the same shell page and
embedded font as the main app. Examples can include `gl_header.h` and
`clay_renderer_gles3.h` from `src/`.

The main tracker prototype in `src/main.cpp` is built as `app.html` and is
the catalog's default example.
