BUILD_PLATFORM ?= macos
PLATFORM_BUILD := build/$(BUILD_PLATFORM)
BIN := $(PLATFORM_BUILD)/bin/hello-clay
OBJ := $(PLATFORM_BUILD)/obj/hello-clay/main.o

SDL2_CFLAGS := $(shell pkg-config --cflags sdl2 2>/dev/null)
SDL2_LIBS := $(shell pkg-config --libs sdl2 2>/dev/null)

CXXFLAGS := -std=c++20 -Wall -Wextra -O2 -Ithird_party/clay -Ithird_party/stb -Ithird_party/angle/include $(SDL2_CFLAGS)
LDFLAGS := $(SDL2_LIBS) -Lthird_party/gles4mac/lib -lGLESv2 -lEGL -Wl,-rpath,@executable_path/../../../third_party/gles4mac/lib -framework Cocoa -lm

.PHONY: native run clean check-deps

native: check-deps $(BIN)

run: native
	./$(BIN)

check-deps:
	@pkg-config --exists sdl2 || { echo "SDL2 not found via pkg-config. Install it with: brew install sdl2 pkg-config"; exit 1; }
	@test -f third_party/clay/clay.h || { echo "Missing third_party/clay/clay.h"; exit 1; }
	@test -f third_party/stb/stb_truetype.h || { echo "Missing third_party/stb/stb_truetype.h"; exit 1; }
	@test -f third_party/gles4mac/lib/libGLESv2.dylib || { echo "Missing third_party/gles4mac/lib/libGLESv2.dylib"; exit 1; }
	@test -f third_party/gles4mac/lib/libEGL.dylib || { echo "Missing third_party/gles4mac/lib/libEGL.dylib"; exit 1; }
	@test -f third_party/gles4mac/lib/libdawn_proc.dylib || { echo "Missing third_party/gles4mac/lib/libdawn_proc.dylib"; exit 1; }
	@test -f third_party/gles4mac/lib/libdawn_native.dylib || { echo "Missing third_party/gles4mac/lib/libdawn_native.dylib"; exit 1; }
	@test -f third_party/gles4mac/lib/libwebgpu_dawn.dylib || { echo "Missing third_party/gles4mac/lib/libwebgpu_dawn.dylib"; exit 1; }

$(BIN): $(OBJ)
	mkdir -p $(dir $@)
	c++ $^ $(LDFLAGS) -o $@

$(OBJ): src/main.cpp src/gl_header.h src/clay_renderer_gles3.h third_party/clay/clay.h third_party/stb/stb_truetype.h
	mkdir -p $(dir $@)
	c++ $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf build
