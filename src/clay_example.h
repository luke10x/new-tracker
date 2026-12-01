#pragma once

// Shared harness for catalog examples. Include after the Clay and
// stb_truetype implementations, then call clay_example::Run(title, build).
// The build callback declares one frame of Clay layout; the harness owns
// the SDL window, font atlas, scroll updates, and rendering.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <functional>
#include <vector>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

namespace clay_example {

struct Input {
    Clay_Vector2 pointer{};
    bool pointerDown = false;
    float deltaTime = 0.0f;
    int width = 0;
    int height = 0;
};

inline void Text(const char *text, Clay_Color color, uint16_t fontSize, Clay_TextElementConfigWrapMode wrap = CLAY_TEXT_WRAP_WORDS) {
    Clay_String str{};
    str.isStaticallyAllocated = false;
    str.length = static_cast<int32_t>(std::strlen(text));
    str.chars = text;
    CLAY_TEXT(str, CLAY_TEXT_CONFIG({ .textColor = color, .fontId = 0, .fontSize = fontSize, .wrapMode = wrap }));
}

namespace detail {

struct FontAtlas {
    stbtt_bakedchar chars[96]{};
    int atlasW = 512;
    int atlasH = 512;
    float bakePxH = 64.0f;
    float ascentPx = 0.0f;
    float descentPx = 0.0f;
    GLuint texture = 0;
};

inline bool ReadFile(const char *path, std::vector<unsigned char> &out) {
    SDL_RWops *rw = SDL_RWFromFile(path, "rb");
    if (!rw) return false;
    const Sint64 size = SDL_RWsize(rw);
    if (size <= 0) { SDL_RWclose(rw); return false; }
    out.resize(static_cast<size_t>(size));
    const size_t read = SDL_RWread(rw, out.data(), 1, static_cast<size_t>(size));
    SDL_RWclose(rw);
    return read == static_cast<size_t>(size);
}

inline bool LoadFont(FontAtlas &font) {
    const char *paths[] = {
#ifdef __EMSCRIPTEN__
        "/fonts/Roboto-Regular.ttf",
#endif
        "assets/files/Roboto-Regular.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/Library/Fonts/Arial.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
        "/System/Library/Fonts/SFNS.ttf",
    };
    for (const char *path : paths) {
        std::vector<unsigned char> data;
        if (!ReadFile(path, data)) continue;
        const int offset = stbtt_GetFontOffsetForIndex(data.data(), 0);
        if (offset < 0) continue;
        stbtt_fontinfo info{};
        if (!stbtt_InitFont(&info, data.data(), offset)) continue;
        std::vector<unsigned char> atlas(static_cast<size_t>(font.atlasW * font.atlasH));
        const int result = stbtt_BakeFontBitmap(data.data(), offset, font.bakePxH, atlas.data(), font.atlasW, font.atlasH, 32, 96, font.chars);
        if (result <= 0) continue;
        int ascent = 0, descent = 0, lineGap = 0;
        stbtt_GetFontVMetrics(&info, &ascent, &descent, &lineGap);
        const float scale = stbtt_ScaleForPixelHeight(&info, font.bakePxH);
        font.ascentPx = static_cast<float>(ascent) * scale;
        font.descentPx = static_cast<float>(descent) * scale;
        glGenTextures(1, &font.texture);
        glBindTexture(GL_TEXTURE_2D, font.texture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, font.atlasW, font.atlasH, 0, GL_RED, GL_UNSIGNED_BYTE, atlas.data());
        glBindTexture(GL_TEXTURE_2D, 0);
        return true;
    }
    return false;
}

inline Clay_Dimensions MeasureText(Clay_StringSlice text, Clay_TextElementConfig *config, void *userData) {
    Clay_Dimensions result{};
    FontAtlas *font = static_cast<FontAtlas *>(userData);
    if (!font || !config) return result;
    const float scale = static_cast<float>(config->fontSize) / font->bakePxH;
    const float lineHeight = config->lineHeight > 0 ? static_cast<float>(config->lineHeight) : (font->ascentPx - font->descentPx) * scale;
    float x = 0.0f, maxX = 0.0f;
    int lines = 1;
    for (int i = 0; i < text.length; ++i) {
        const unsigned char c = static_cast<unsigned char>(text.chars[i]);
        if (c == '\n') { maxX = std::max(maxX, x); x = 0.0f; ++lines; continue; }
        if (c < 32 || c >= 128) { x += font->bakePxH * 0.25f * scale + static_cast<float>(config->letterSpacing); continue; }
        x += font->chars[c - 32].xadvance * scale + static_cast<float>(config->letterSpacing);
    }
    result.width = std::max(maxX, x);
    result.height = lineHeight * static_cast<float>(lines);
    return result;
}

inline void RenderText(Clay_RenderCommand *cmd, Gles3_QuadInstanceArray *quads, void *userData) {
    if (!cmd || !quads || !userData) return;
    FontAtlas *font = static_cast<FontAtlas *>(userData);
    const Clay_TextRenderData &text = cmd->renderData.text;
    const float scale = static_cast<float>(text.fontSize) / font->bakePxH;
    const float lineHeight = (font->ascentPx - font->descentPx) * scale;
    const float r = static_cast<float>(text.textColor.r) / 255.0f;
    const float g = static_cast<float>(text.textColor.g) / 255.0f;
    const float b = static_cast<float>(text.textColor.b) / 255.0f;
    const float a = static_cast<float>(text.textColor.a) / 255.0f;
    float x = cmd->boundingBox.x;
    float y = cmd->boundingBox.y + font->ascentPx * scale;
    for (int i = 0; i < text.stringContents.length; ++i) {
        const unsigned char c = static_cast<unsigned char>(text.stringContents.chars[i]);
        if (c == '\n') { x = cmd->boundingBox.x; y += lineHeight; continue; }
        if (c < 32 || c >= 128) { x += font->bakePxH * 0.25f * scale + static_cast<float>(text.letterSpacing); continue; }
        const stbtt_bakedchar &bc = font->chars[c - 32];
        if (c != ' ') {
            if (quads->count >= quads->capacity) break;
            RectInstance &dst = quads->instData[quads->count++];
            dst = RectInstance{};
            dst.x = x + bc.xoff * scale;
            dst.y = y + bc.yoff * scale;
            dst.w = static_cast<float>(bc.x1 - bc.x0) * scale;
            dst.h = static_cast<float>(bc.y1 - bc.y0) * scale;
            dst.u0 = static_cast<float>(bc.x0) / static_cast<float>(font->atlasW);
            dst.v0 = static_cast<float>(bc.y0) / static_cast<float>(font->atlasH);
            dst.u1 = static_cast<float>(bc.x1) / static_cast<float>(font->atlasW);
            dst.v1 = static_cast<float>(bc.y1) / static_cast<float>(font->atlasH);
            dst.r = r; dst.g = g; dst.b = b; dst.a = a;
            dst.texToUse = 4.0f;
        }
        x += bc.xadvance * scale + static_cast<float>(text.letterSpacing);
    }
}

inline void ErrorHandler(Clay_ErrorData errorData) {
    std::fprintf(stderr, "Clay error: %.*s\n", static_cast<int>(errorData.errorText.length), errorData.errorText.chars);
}

inline void FrameTrampoline(void *arg) {
    auto *frame = static_cast<std::function<void()> *>(arg);
    if (frame && *frame) (*frame)();
}

} // namespace detail

inline int Run(const char *title, std::function<void(const Input &)> build) {
    SDL_SetHint(SDL_HINT_VIDEO_HIGHDPI_DISABLED, "1");
    SDL_SetHint(SDL_HINT_OPENGL_ES_DRIVER, "1");
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);

    SDL_Window *window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 640, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_SHOWN);
    if (!window) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    if (!glContext) {
        std::fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_GL_MakeCurrent(window, glContext);
    SDL_GL_SetSwapInterval(1);

    int windowW = 960, windowH = 640, drawableW = 960, drawableH = 640;
    auto updateSizes = [&]() {
        SDL_GetWindowSize(window, &windowW, &windowH);
        SDL_GL_GetDrawableSize(window, &drawableW, &drawableH);
        if (drawableW <= 0) drawableW = windowW;
        if (drawableH <= 0) drawableH = windowH;
        glViewport(0, 0, drawableW, drawableH);
    };
    updateSizes();

    detail::FontAtlas font;
    if (!detail::LoadFont(font)) {
        std::fprintf(stderr, "Could not load a TTF font for stb_truetype.\n");
        SDL_GL_DeleteContext(glContext);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    Clay_SetMaxElementCount(8192);
    const size_t clayMemorySize = Clay_MinMemorySize();
    void *clayMemory = std::malloc(clayMemorySize);
    if (!clayMemory) {
        glDeleteTextures(1, &font.texture);
        SDL_GL_DeleteContext(glContext);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    Clay_Arena arena{};
    arena.capacity = clayMemorySize;
    arena.memory = static_cast<char *>(clayMemory);
    Clay_Dimensions dimensions{};
    dimensions.width = static_cast<float>(drawableW);
    dimensions.height = static_cast<float>(drawableH);
    Clay_ErrorHandler errorHandler{};
    errorHandler.errorHandlerFunction = detail::ErrorHandler;
    Clay_Context *clayContext = Clay_Initialize(arena, dimensions, errorHandler);
    if (!clayContext) {
        std::free(clayMemory);
        glDeleteTextures(1, &font.texture);
        SDL_GL_DeleteContext(glContext);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    Clay_SetCurrentContext(clayContext);
    Clay_SetMeasureTextFunction(detail::MeasureText, &font);

    Gles3_Renderer renderer{};
    Gles3_Initialize(&renderer, 8192);
    renderer.fontTextures[0] = font.texture;
    Gles3_SetRenderTextFunction(&renderer, detail::RenderText, &font);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    bool running = true;
    Uint64 lastTicks = SDL_GetTicks64();
    std::function<void()> frame = [&]() {
        const Uint64 nowTicks = SDL_GetTicks64();
        const float deltaTime = std::max(0.001f, static_cast<float>(nowTicks - lastTicks) / 1000.0f);
        lastTicks = nowTicks;
        Clay_Vector2 scrollDelta{};
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_MOUSEWHEEL) {
                const float wheelY = event.wheel.preciseY != 0.0f ? event.wheel.preciseY : static_cast<float>(event.wheel.y);
                const float wheelX = event.wheel.preciseX != 0.0f ? event.wheel.preciseX : static_cast<float>(event.wheel.x);
                scrollDelta.x += wheelX * 3.0f;
                scrollDelta.y += wheelY * 3.0f;
            } else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
                running = false;
            } else if (event.type == SDL_WINDOWEVENT && (event.window.event == SDL_WINDOWEVENT_RESIZED || event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)) {
                updateSizes();
            }
        }
        int mouseX = 0, mouseY = 0;
        const Uint32 mouseState = SDL_GetMouseState(&mouseX, &mouseY);
        const float scaleX = windowW > 0 ? static_cast<float>(drawableW) / static_cast<float>(windowW) : 1.0f;
        const float scaleY = windowH > 0 ? static_cast<float>(drawableH) / static_cast<float>(windowH) : 1.0f;
        Input input{};
        input.pointer.x = static_cast<float>(mouseX) * scaleX;
        input.pointer.y = static_cast<float>(mouseY) * scaleY;
        input.pointerDown = (mouseState & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;
        input.deltaTime = deltaTime;
        input.width = drawableW;
        input.height = drawableH;
        Clay_SetPointerState(input.pointer, input.pointerDown);
        Clay_Dimensions layoutDimensions{};
        layoutDimensions.width = static_cast<float>(drawableW);
        layoutDimensions.height = static_cast<float>(drawableH);
        Clay_SetLayoutDimensions(layoutDimensions);
        Clay_UpdateScrollContainers(true, scrollDelta, deltaTime);
        Clay_BeginLayout();
        build(input);
        Clay_RenderCommandArray commands = Clay_EndLayout();
        glClearColor(0.09f, 0.10f, 0.13f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        Gles3_Render(&renderer, commands, &font, scaleX);
        SDL_GL_SwapWindow(window);
#ifdef __EMSCRIPTEN__
        if (!running) emscripten_cancel_main_loop();
#endif
    };

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg(detail::FrameTrampoline, &frame, 0, true);
#else
    while (running) frame();
#endif

    glDeleteTextures(1, &font.texture);
    std::free(renderer.quadInstanceArray.instData);
    std::free(clayMemory);
    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

} // namespace clay_example
