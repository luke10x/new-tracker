#include "gl_header.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include <functional>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#define CLAY_IMPLEMENTATION
#define CLAY_RENDERER_GLES3_IMPLEMENTATION
#include "clay_renderer_gles3.h"
#undef CLAY_RENDERER_GLES3_IMPLEMENTATION
#undef CLAY_IMPLEMENTATION

#define STB_TRUETYPE_IMPLEMENTATION
#include <stb_truetype.h>

namespace {

struct FontAtlas {
    stbtt_bakedchar chars[96]{};
    int atlasW = 512;
    int atlasH = 512;
    float bakePxH = 64.0f;
    float ascentPx = 0.0f;
    float descentPx = 0.0f;
    GLuint texture = 0;
};

bool ReadFile(const char *path, std::vector<unsigned char> &out) {
    SDL_RWops *rw = SDL_RWFromFile(path, "rb");
    if (!rw) {
        return false;
    }

    const Sint64 size = SDL_RWsize(rw);
    if (size <= 0) {
        SDL_RWclose(rw);
        return false;
    }

    out.resize(static_cast<size_t>(size));
    const size_t read = SDL_RWread(rw, out.data(), 1, static_cast<size_t>(size));
    SDL_RWclose(rw);
    return read == static_cast<size_t>(size);
}

bool LoadFont(FontAtlas &font) {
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
        if (!ReadFile(path, data)) {
            continue;
        }

        const int offset = stbtt_GetFontOffsetForIndex(data.data(), 0);
        if (offset < 0) {
            continue;
        }

        stbtt_fontinfo info{};
        if (!stbtt_InitFont(&info, data.data(), offset)) {
            continue;
        }

        std::vector<unsigned char> atlas(static_cast<size_t>(font.atlasW * font.atlasH));
        const int result = stbtt_BakeFontBitmap(
            data.data(),
            offset,
            font.bakePxH,
            atlas.data(),
            font.atlasW,
            font.atlasH,
            32,
            96,
            font.chars);
        if (result <= 0) {
            continue;
        }

        int ascent = 0;
        int descent = 0;
        int lineGap = 0;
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

Clay_Dimensions MeasureText(Clay_StringSlice text, Clay_TextElementConfig *config, void *userData) {
    Clay_Dimensions result{};
    result.width = 0.0f;
    result.height = 0.0f;

    FontAtlas *font = static_cast<FontAtlas *>(userData);
    if (!font || !config) {
        return result;
    }

    const float scale = static_cast<float>(config->fontSize) / font->bakePxH;
    const float lineHeight = config->lineHeight > 0
        ? static_cast<float>(config->lineHeight)
        : (font->ascentPx - font->descentPx) * scale;

    float x = 0.0f;
    float maxX = 0.0f;
    int lines = 1;
    for (int i = 0; i < text.length; ++i) {
        const unsigned char c = static_cast<unsigned char>(text.chars[i]);
        if (c == '\n') {
            if (x > maxX) {
                maxX = x;
            }
            x = 0.0f;
            ++lines;
            continue;
        }
        if (c < 32 || c >= 128) {
            x += font->bakePxH * 0.25f * scale + static_cast<float>(config->letterSpacing);
            continue;
        }
        const stbtt_bakedchar &bc = font->chars[c - 32];
        x += bc.xadvance * scale + static_cast<float>(config->letterSpacing);
    }
    if (x > maxX) {
        maxX = x;
    }

    result.width = maxX;
    result.height = lineHeight * static_cast<float>(lines);
    return result;
}

void RenderText(Clay_RenderCommand *cmd, Gles3_QuadInstanceArray *quads, void *userData) {
    if (!cmd || !quads || !userData) {
        return;
    }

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
        if (c == '\n') {
            x = cmd->boundingBox.x;
            y += lineHeight;
            continue;
        }
        if (c < 32 || c >= 128) {
            x += font->bakePxH * 0.25f * scale + static_cast<float>(text.letterSpacing);
            continue;
        }

        const stbtt_bakedchar &bc = font->chars[c - 32];
        if (c != ' ') {
            if (quads->count >= quads->capacity) {
                std::fprintf(stderr, "Clay renderer: instance overflow!\n");
                break;
            }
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
            dst.r = r;
            dst.g = g;
            dst.b = b;
            dst.a = a;
            dst.texToUse = 4.0f;
        }
        x += bc.xadvance * scale + static_cast<float>(text.letterSpacing);
    }
}

void ErrorHandler(Clay_ErrorData errorData) {
    std::fprintf(stderr, "Clay error: %.*s\n", static_cast<int>(errorData.errorText.length), errorData.errorText.chars);
}

Clay_String MakeString(const char *chars) {
    Clay_String result{};
    result.isStaticallyAllocated = false;
    result.length = static_cast<int32_t>(std::strlen(chars));
    result.chars = chars;
    return result;
}

struct AppState {
    static constexpr int kTrackCount = 16;
    static constexpr int kRowCount = 64;
    static constexpr float kRowHeight = 22.0f;

    int cursorRow = 0;
    int cursorTrack = 0;
    int pattern = 0;
    int bpm = 125;
    int octave = 4;
    char rowText[kRowCount][4]{};
    char noteText[kRowCount][kTrackCount][4]{};
    char fxText[kRowCount][kTrackCount][4]{};
    bool hasNote[kRowCount][kTrackCount]{};
    char cursorText[64]{};
    char patternText[16]{};
    char bpmText[16]{};
    char octaveText[16]{};
};

void InitGridText(AppState &state) {
    const char *notes[] = { "C-4", "D-4", "E-4", "G-4", "A-4", "C-5", "E-5", "G-5" };
    for (int row = 0; row < AppState::kRowCount; ++row) {
        std::snprintf(state.rowText[row], sizeof(state.rowText[row]), "%02X", row);
        for (int track = 0; track < AppState::kTrackCount; ++track) {
            const int seed = row * 3 + track * 5;
            state.hasNote[row][track] = seed % 17 == 0;
            if (state.hasNote[row][track]) {
                std::snprintf(state.noteText[row][track], sizeof(state.noteText[row][track]), "%s", notes[(row + track) % 8]);
            } else {
                std::snprintf(state.noteText[row][track], sizeof(state.noteText[row][track]), "---");
            }
            if (row % 8 == 0 && track == 0) {
                std::snprintf(state.fxText[row][track], sizeof(state.fxText[row][track]), "F01");
            } else if (seed % 29 == 0) {
                std::snprintf(state.fxText[row][track], sizeof(state.fxText[row][track]), "A0%d", (track % 4) + 1);
            } else {
                std::snprintf(state.fxText[row][track], sizeof(state.fxText[row][track]), "---");
            }
        }
    }
}

void RefreshHoodText(AppState &state) {
    std::snprintf(state.cursorText, sizeof(state.cursorText), "Cursor %02X / TRK %d", state.cursorRow, state.cursorTrack + 1);
    std::snprintf(state.patternText, sizeof(state.patternText), "%02X", state.pattern);
    std::snprintf(state.bpmText, sizeof(state.bpmText), "%d", state.bpm);
    std::snprintf(state.octaveText, sizeof(state.octaveText), "%d", state.octave);
}

void EnsureCursorVisible(AppState &state, int drawableW) {
    const float unit = std::max(18.0f, static_cast<float>(drawableW) / 24.0f);
    const float rowNumberWidth = unit * 2.0f;
    const float trackWidth = unit * 3.0f;

    Clay_ScrollContainerData vData = Clay_GetScrollContainerData(CLAY_ID("GridScroll"));
    if (vData.found && vData.scrollPosition) {
        const float viewportH = vData.scrollContainerDimensions.height;
        const float contentH = vData.contentDimensions.height;
        const float rowTop = static_cast<float>(state.cursorRow) * AppState::kRowHeight;
        const float rowBottom = rowTop + AppState::kRowHeight;
        float y = vData.scrollPosition->y;
        if (rowTop + y < 0.0f) {
            y = -rowTop;
        }
        if (rowBottom + y > viewportH) {
            y = viewportH - rowBottom;
        }
        const float minY = -std::max(contentH - viewportH, 0.0f);
        vData.scrollPosition->y = std::clamp(y, minY, 0.0f);
    }

    Clay_ScrollContainerData hData = Clay_GetScrollContainerData(CLAY_ID("GridHScroll"));
    if (hData.found && hData.scrollPosition) {
        const float viewportW = hData.scrollContainerDimensions.width;
        const float contentW = hData.contentDimensions.width;
        const float cellLeft = rowNumberWidth + static_cast<float>(state.cursorTrack) * trackWidth;
        const float cellRight = cellLeft + trackWidth;
        float x = hData.scrollPosition->x;
        if (cellLeft + x < 0.0f) {
            x = -cellLeft;
        }
        if (cellRight + x > viewportW) {
            x = viewportW - cellRight;
        }
        const float minX = -std::max(contentW - viewportW, 0.0f);
        hData.scrollPosition->x = std::clamp(x, minX, 0.0f);
    }
}

void Text(const char *text, Clay_Color color, uint16_t fontSize) {
    CLAY_TEXT(MakeString(text), CLAY_TEXT_CONFIG({
        .textColor = color,
        .fontId = 0,
        .fontSize = fontSize,
        .wrapMode = CLAY_TEXT_WRAP_NONE,
    }));
}

void HoodChip(const char *label, const char *value, int index) {
    CLAY(CLAY_IDI("HoodChip", index), {
        .layout = {
            .sizing = { CLAY_SIZING_FIT(), CLAY_SIZING_FIXED(34) },
            .padding = { 10, 10, 6, 6 },
            .childGap = 6,
            .childAlignment = { CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER },
            .layoutDirection = CLAY_LEFT_TO_RIGHT,
        },
        .backgroundColor = { 31, 35, 48, 255 },
        .border = { .color = { 70, 76, 96, 255 }, .width = CLAY_BORDER_ALL(1) },
        .cornerRadius = CLAY_CORNER_RADIUS(6),
    }) {
        Text(label, { 139, 148, 170, 255 }, 12);
        Text(value, { 235, 238, 248, 255 }, 14);
    }
}

void BuildUi(AppState &state, int drawableW) {
    RefreshHoodText(state);
    const float unit = std::max(18.0f, static_cast<float>(drawableW) / 24.0f);
    const float rowNumberWidth = unit * 2.0f;
    const float trackWidth = unit * 3.0f;
    const float noteWidth = unit * 2.0f;
    const float fxWidth = unit;
    const float contentWidth = rowNumberWidth + trackWidth * static_cast<float>(AppState::kTrackCount);
    const char *trackNames[] = { "TRK 1", "TRK 2", "TRK 3", "TRK 4", "TRK 5", "TRK 6", "TRK 7", "TRK 8", "TRK 9", "TRK 10", "TRK 11", "TRK 12", "TRK 13", "TRK 14", "TRK 15", "TRK 16" };

    CLAY(CLAY_ID("Root"), {
        .layout = {
            .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_GROW() },
            .padding = { 0, 0, 0, 0 },
            .childGap = 0,
            .layoutDirection = CLAY_TOP_TO_BOTTOM,
        },
        .backgroundColor = { 18, 20, 27, 255 },
    }) {
        CLAY(CLAY_ID("StaticHood"), {
            .layout = {
                .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_PERCENT(0.5f) },
                .padding = { 18, 18, 18, 18 },
                .childGap = 14,
                .layoutDirection = CLAY_TOP_TO_BOTTOM,
            },
            .backgroundColor = { 27, 30, 40, 255 },
            .border = { .color = { 70, 76, 96, 255 }, .width = { .bottom = 1 } },
        }) {
            CLAY(CLAY_ID("HoodTitleRow"), {
                .layout = {
                    .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_FIT() },
                    .childGap = 12,
                    .childAlignment = { CLAY_ALIGN_X_LEFT, CLAY_ALIGN_Y_CENTER },
                    .layoutDirection = CLAY_LEFT_TO_RIGHT,
                },
            }) {
                Text("NEW TRACKER", { 255, 255, 255, 255 }, 30);
                Text("static hood", { 139, 148, 170, 255 }, 14);
            }
            CLAY(CLAY_ID("HoodChips"), {
                .layout = {
                    .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_FIT() },
                    .childGap = 8,
                    .childAlignment = { CLAY_ALIGN_X_LEFT, CLAY_ALIGN_Y_CENTER },
                    .layoutDirection = CLAY_LEFT_TO_RIGHT,
                },
            }) {
                HoodChip("PAT", state.patternText, 0);
                HoodChip("BPM", state.bpmText, 1);
                HoodChip("OCT", state.octaveText, 2);
                HoodChip("POS", state.cursorText, 3);
            }
            Text("Arrows move the cursor. Drag or wheel scrolls; Shift+wheel also scrolls sideways.", { 170, 178, 198, 255 }, 15);
            Text("The hood stays fixed; the wide note grid scrolls under it.", { 120, 129, 152, 255 }, 13);
        }

        CLAY(CLAY_ID("GridShell"), {
            .layout = {
                .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_PERCENT(0.5f) },
                .padding = { 0, 0, 0, 0 },
                .childGap = 0,
                .layoutDirection = CLAY_TOP_TO_BOTTOM,
            },
            .backgroundColor = { 18, 20, 27, 255 },
        }) {
            CLAY(CLAY_ID("GridHScroll"), {
                .layout = {
                    .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_GROW() },
                    .padding = { 0, 0, 0, 0 },
                    .childGap = 0,
                    .layoutDirection = CLAY_TOP_TO_BOTTOM,
                },
                .backgroundColor = { 18, 20, 27, 255 },
                .clip = { .horizontal = true, .childOffset = Clay_GetScrollOffset() },
            }) {
            CLAY(CLAY_ID("GridContent"), {
                .layout = {
                    .sizing = { CLAY_SIZING_FIXED(contentWidth), CLAY_SIZING_GROW() },
                    .padding = { 0, 0, 0, 0 },
                    .childGap = 0,
                    .layoutDirection = CLAY_TOP_TO_BOTTOM,
                },
            }) {
            CLAY(CLAY_ID("TrackHeader"), {
                .layout = {
                    .sizing = { CLAY_SIZING_FIXED(contentWidth), CLAY_SIZING_FIXED(24) },
                    .childGap = 0,
                    .childAlignment = { CLAY_ALIGN_X_LEFT, CLAY_ALIGN_Y_CENTER },
                    .layoutDirection = CLAY_LEFT_TO_RIGHT,
                },
                .backgroundColor = { 35, 39, 53, 255 },
                .border = { .color = { 70, 76, 96, 255 }, .width = { .bottom = 1 } },
            }) {
                CLAY(CLAY_ID("RowHeader"), {
                    .layout = {
                        .sizing = { CLAY_SIZING_FIXED(rowNumberWidth), CLAY_SIZING_GROW() },
                        .padding = { 6, 6, 0, 0 },
                        .childAlignment = { CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER },
                    },
                    .border = { .color = { 70, 76, 96, 255 }, .width = { .right = 1 } },
                }) {
                    Text("ROW", { 139, 148, 170, 255 }, 12);
                }
                for (int track = 0; track < AppState::kTrackCount; ++track) {
                    CLAY(CLAY_IDI("TrackHeaderCell", track), {
                        .layout = {
                            .sizing = { CLAY_SIZING_FIXED(trackWidth), CLAY_SIZING_GROW() },
                            .padding = { 6, 6, 0, 0 },
                            .childAlignment = { CLAY_ALIGN_X_LEFT, CLAY_ALIGN_Y_CENTER },
                        },
                        .border = { .color = { 70, 76, 96, 255 }, .width = { .right = 1 } },
                    }) {
                        Text(trackNames[track], { 190, 198, 214, 255 }, 12);
                    }
                }
            }

            CLAY(CLAY_ID("GridScroll"), {
                .layout = {
                    .sizing = { CLAY_SIZING_FIXED(contentWidth), CLAY_SIZING_GROW() },
                    .padding = { 0, 0, 0, 0 },
                    .childGap = 0,
                    .layoutDirection = CLAY_TOP_TO_BOTTOM,
                },
                .backgroundColor = { 18, 20, 27, 255 },
                .clip = { .vertical = true, .childOffset = Clay_GetScrollOffset() },
            }) {
                for (int row = 0; row < AppState::kRowCount; ++row) {
                    const bool currentRow = row == state.cursorRow;
                    const Clay_Color rowBg = currentRow ? Clay_Color{ 43, 48, 70, 255 } : (row % 4 == 0 ? Clay_Color{ 29, 32, 43, 255 } : Clay_Color{ 24, 26, 34, 255 });
                    CLAY(CLAY_IDI("GridRow", row), {
                        .layout = {
                            .sizing = { CLAY_SIZING_FIXED(contentWidth), CLAY_SIZING_FIXED(AppState::kRowHeight) },
                            .childGap = 0,
                            .childAlignment = { CLAY_ALIGN_X_LEFT, CLAY_ALIGN_Y_CENTER },
                            .layoutDirection = CLAY_LEFT_TO_RIGHT,
                        },
                        .backgroundColor = rowBg,
                    }) {
                        CLAY(CLAY_IDI("RowNumber", row), {
                            .layout = {
                                .sizing = { CLAY_SIZING_FIXED(rowNumberWidth), CLAY_SIZING_GROW() },
                                .padding = { 6, 6, 0, 0 },
                                .childAlignment = { CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER },
                            },
                            .border = { .color = { 55, 60, 78, 255 }, .width = { .right = 1, .bottom = 1 } },
                        }) {
                            Text(state.rowText[row], currentRow ? Clay_Color{ 255, 255, 255, 255 } : Clay_Color{ 139, 148, 170, 255 }, 12);
                        }
                        for (int track = 0; track < AppState::kTrackCount; ++track) {
                            const int cellIndex = row * AppState::kTrackCount + track;
                            const bool cursorCell = currentRow && track == state.cursorTrack;
                            const bool hasNote = state.hasNote[row][track];
                            const bool hasFx = state.fxText[row][track][0] != '-';
                            const Clay_Color cellBg = cursorCell ? Clay_Color{ 104, 84, 244, 255 } : Clay_Color{ 0, 0, 0, 0 };
                            const Clay_Color noteBg = hasNote ? Clay_Color{ 52, 58, 82, 255 } : Clay_Color{ 0, 0, 0, 0 };
                            const Clay_Color noteTextColor = cursorCell ? Clay_Color{ 255, 255, 255, 255 } : (hasNote ? Clay_Color{ 235, 238, 248, 255 } : Clay_Color{ 105, 113, 134, 255 });
                            CLAY(CLAY_IDI("GridCell", cellIndex), {
                                .layout = {
                                    .sizing = { CLAY_SIZING_FIXED(trackWidth), CLAY_SIZING_GROW() },
                                    .padding = { 0, 0, 0, 0 },
                                    .childGap = 0,
                                    .childAlignment = { CLAY_ALIGN_X_LEFT, CLAY_ALIGN_Y_CENTER },
                                    .layoutDirection = CLAY_LEFT_TO_RIGHT,
                                },
                                .backgroundColor = cellBg,
                                .border = { .color = { 55, 60, 78, 255 }, .width = { .right = 1, .bottom = 1 } },
                            }) {
                                CLAY(CLAY_IDI("NoteBox", cellIndex), {
                                    .layout = {
                                        .sizing = { CLAY_SIZING_FIXED(noteWidth), CLAY_SIZING_GROW() },
                                        .childAlignment = { CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER },
                                    },
                                    .backgroundColor = noteBg,
                                    .border = { .color = { 55, 60, 78, 255 }, .width = { .right = 1 } },
                                }) {
                                    Text(state.noteText[row][track], noteTextColor, 12);
                                }
                                CLAY(CLAY_IDI("FxBox", cellIndex), {
                                    .layout = {
                                        .sizing = { CLAY_SIZING_FIXED(fxWidth), CLAY_SIZING_GROW() },
                                        .childAlignment = { CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER },
                                    },
                                }) {
                                    if (hasFx) {
                                        CLAY(CLAY_IDI("FxBar", cellIndex), {
                                            .layout = { .sizing = { CLAY_SIZING_FIXED(fxWidth * 0.55f), CLAY_SIZING_FIXED(4) } },
                                            .backgroundColor = cursorCell ? Clay_Color{ 255, 255, 255, 255 } : Clay_Color{ 104, 84, 244, 255 },
                                            .cornerRadius = CLAY_CORNER_RADIUS(2),
                                        }) {}
                                    } else {
                                        Text(".", { 80, 88, 108, 255 }, 12);
                                    }
                                }
                            }
                        }
                    }
                }
            }
                }
            }
        }
    }
}

void FrameTrampoline(void *arg) {
    auto *frame = static_cast<std::function<void()> *>(arg);
    if (frame && *frame) {
        (*frame)();
    }
}

} // namespace

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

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

    SDL_Window *window = SDL_CreateWindow(
        "New Tracker",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        960,
        640,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_SHOWN);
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

    int windowW = 960;
    int windowH = 640;
    int drawableW = 960;
    int drawableH = 640;
    auto updateSizes = [&]() {
        SDL_GetWindowSize(window, &windowW, &windowH);
        SDL_GL_GetDrawableSize(window, &drawableW, &drawableH);
        if (drawableW <= 0) {
            drawableW = windowW;
        }
        if (drawableH <= 0) {
            drawableH = windowH;
        }
        glViewport(0, 0, drawableW, drawableH);
    };
    updateSizes();

    FontAtlas font;
    if (!LoadFont(font)) {
        std::fprintf(stderr, "Could not load a system TTF font for stb_truetype.\n");
        SDL_GL_DeleteContext(glContext);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    Clay_SetMaxElementCount(16384);
    const size_t clayMemorySize = Clay_MinMemorySize();
    void *clayMemory = std::malloc(clayMemorySize);
    if (!clayMemory) {
        std::fprintf(stderr, "Could not allocate Clay memory.\n");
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
    errorHandler.errorHandlerFunction = ErrorHandler;

    Clay_Context *clayContext = Clay_Initialize(arena, dimensions, errorHandler);
    if (!clayContext) {
        std::fprintf(stderr, "Clay_Initialize failed.\n");
        std::free(clayMemory);
        glDeleteTextures(1, &font.texture);
        SDL_GL_DeleteContext(glContext);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    Clay_SetCurrentContext(clayContext);
    Clay_SetMeasureTextFunction(MeasureText, &font);

    Gles3_Renderer renderer{};
    Gles3_Initialize(&renderer, 16384);
    renderer.fontTextures[0] = font.texture;
    Gles3_SetRenderTextFunction(&renderer, RenderText, &font);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    AppState state;
    InitGridText(state);
    Uint64 lastTicks = SDL_GetTicks64();
    bool draggingGrid = false;
    float lastDragX = 0.0f;

    bool running = true;
    std::function<void()> frame = [&]() {
        const Uint64 nowTicks = SDL_GetTicks64();
        const float deltaTime = std::max(0.001f, static_cast<float>(nowTicks - lastTicks) / 1000.0f);
        lastTicks = nowTicks;
        Clay_Vector2 scrollDelta{};
        bool cursorMoved = false;
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_MOUSEWHEEL) {
                const float wheelY = event.wheel.preciseY != 0.0f ? event.wheel.preciseY : static_cast<float>(event.wheel.y);
                const float wheelX = event.wheel.preciseX != 0.0f ? event.wheel.preciseX : static_cast<float>(event.wheel.x);
                scrollDelta.x += wheelX * 3.0f;
                if ((SDL_GetModState() & KMOD_SHIFT) != 0) {
                    scrollDelta.x += wheelY * 3.0f;
                } else {
                    scrollDelta.y += wheelY * 3.0f;
                }
            } else if (event.type == SDL_KEYDOWN) {
                switch (event.key.keysym.sym) {
                    case SDLK_ESCAPE:
                        running = false;
                        break;
                    case SDLK_UP:
                        state.cursorRow = std::max(0, state.cursorRow - 1);
                        cursorMoved = true;
                        break;
                    case SDLK_DOWN:
                        state.cursorRow = std::min(AppState::kRowCount - 1, state.cursorRow + 1);
                        cursorMoved = true;
                        break;
                    case SDLK_LEFT:
                        state.cursorTrack = std::max(0, state.cursorTrack - 1);
                        cursorMoved = true;
                        break;
                    case SDLK_RIGHT:
                        state.cursorTrack = std::min(AppState::kTrackCount - 1, state.cursorTrack + 1);
                        cursorMoved = true;
                        break;
                    case SDLK_PAGEUP:
                        state.cursorRow = std::max(0, state.cursorRow - 16);
                        cursorMoved = true;
                        break;
                    case SDLK_PAGEDOWN:
                        state.cursorRow = std::min(AppState::kRowCount - 1, state.cursorRow + 16);
                        cursorMoved = true;
                        break;
                    case SDLK_HOME:
                        state.cursorRow = 0;
                        cursorMoved = true;
                        break;
                    case SDLK_END:
                        state.cursorRow = AppState::kRowCount - 1;
                        cursorMoved = true;
                        break;
                    default:
                        break;
                }
            } else if (event.type == SDL_WINDOWEVENT &&
                       (event.window.event == SDL_WINDOWEVENT_RESIZED ||
                        event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)) {
                updateSizes();
            }
        }

        int mouseX = 0;
        int mouseY = 0;
        const Uint32 mouseState = SDL_GetMouseState(&mouseX, &mouseY);
        const float scaleX = windowW > 0 ? static_cast<float>(drawableW) / static_cast<float>(windowW) : 1.0f;
        const float scaleY = windowH > 0 ? static_cast<float>(drawableH) / static_cast<float>(windowH) : 1.0f;
        Clay_Vector2 pointer{};
        pointer.x = static_cast<float>(mouseX) * scaleX;
        pointer.y = static_cast<float>(mouseY) * scaleY;
        Clay_SetPointerState(pointer, (mouseState & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0);

        float dragDeltaX = 0.0f;
        const bool leftDown = (mouseState & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;
        if (leftDown && !draggingGrid && pointer.y >= static_cast<float>(drawableH) * 0.5f) {
            draggingGrid = true;
            lastDragX = pointer.x;
        } else if (leftDown && draggingGrid) {
            dragDeltaX = pointer.x - lastDragX;
            lastDragX = pointer.x;
        } else if (!leftDown) {
            draggingGrid = false;
        }

        Clay_Dimensions layoutDimensions{};
        layoutDimensions.width = static_cast<float>(drawableW);
        layoutDimensions.height = static_cast<float>(drawableH);
        Clay_SetLayoutDimensions(layoutDimensions);
        Clay_Vector2 verticalScrollDelta{};
        verticalScrollDelta.y = scrollDelta.y;
        Clay_UpdateScrollContainers(true, verticalScrollDelta, deltaTime);
        if (scrollDelta.x != 0.0f || dragDeltaX != 0.0f) {
            Clay_ScrollContainerData hData = Clay_GetScrollContainerData(CLAY_ID("GridHScroll"));
            if (hData.found && hData.scrollPosition) {
                const float minX = -std::max(hData.contentDimensions.width - hData.scrollContainerDimensions.width, 0.0f);
                hData.scrollPosition->x = std::clamp(hData.scrollPosition->x + scrollDelta.x * 10.0f + dragDeltaX, minX, 0.0f);
            }
        }

        Clay_BeginLayout();
        BuildUi(state, drawableW);
        Clay_RenderCommandArray commands = Clay_EndLayout();
        if (cursorMoved) {
            EnsureCursorVisible(state, drawableW);
        }

        glClearColor(0.09f, 0.10f, 0.13f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        Gles3_Render(&renderer, commands, &font, scaleX);
        SDL_GL_SwapWindow(window);
#ifdef __EMSCRIPTEN__
        if (!running) {
            emscripten_cancel_main_loop();
        }
#endif
    };

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg(FrameTrampoline, &frame, 0, true);
#else
    while (running) {
        frame();
    }
#endif

    glDeleteTextures(1, &font.texture);
    std::free(renderer.quadInstanceArray.instData);
    std::free(clayMemory);
    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
