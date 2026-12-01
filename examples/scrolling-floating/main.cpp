#include "gl_header.h"

#define CLAY_IMPLEMENTATION
#define CLAY_RENDERER_GLES3_IMPLEMENTATION
#include "clay_renderer_gles3.h"
#undef CLAY_RENDERER_GLES3_IMPLEMENTATION
#undef CLAY_IMPLEMENTATION

#define STB_TRUETYPE_IMPLEMENTATION
#include <stb_truetype.h>

#include "clay_example.h"

#include <cstdio>

namespace {

using clay_example::Text;

const Clay_Color kBg{ 18, 20, 27, 255 };
const Clay_Color kPanel{ 30, 34, 48, 255 };
const Clay_Color kPanelHover{ 52, 58, 86, 255 };
const Clay_Color kBorder{ 80, 88, 112, 255 };
const Clay_Color kText{ 232, 236, 246, 255 };
const Clay_Color kMuted{ 150, 158, 180, 255 };
const Clay_Color kAccent{ 104, 84, 244, 255 };

constexpr int kRowCount = 40;
char rowText[kRowCount][48];
bool rowTextReady = false;

void InitRowText() {
    if (rowTextReady) return;
    for (int i = 0; i < kRowCount; ++i) {
        std::snprintf(rowText[i], sizeof(rowText[i]), "Row %02d - scrollable list item", i);
    }
    rowTextReady = true;
}

void Build(const clay_example::Input &input) {
    (void)input;
    InitRowText();
    const bool tipHovered = Clay_PointerOver(CLAY_ID("TipButton"));

    CLAY(CLAY_ID("Root"), {
        .layout = {
            .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_GROW() },
            .padding = { 20, 20, 20, 20 },
            .childGap = 16,
            .layoutDirection = CLAY_TOP_TO_BOTTOM,
        },
        .backgroundColor = kBg,
    }) {
        Text("Scrolling and floating elements", kText, 26, CLAY_TEXT_WRAP_NONE);
        Text("The list is a Clay scroll container. The badge and tooltip are floating elements attached to their parents.", kMuted, 14);

        CLAY(CLAY_ID("Content"), {
            .layout = {
                .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_GROW() },
                .childGap = 16,
                .layoutDirection = CLAY_LEFT_TO_RIGHT,
            },
        }) {
            CLAY(CLAY_ID("ListPanel"), {
                .layout = {
                    .sizing = { CLAY_SIZING_PERCENT(0.55f), CLAY_SIZING_GROW() },
                    .padding = { 12, 12, 12, 12 },
                    .childGap = 8,
                    .layoutDirection = CLAY_TOP_TO_BOTTOM,
                },
                .backgroundColor = kPanel,
                .cornerRadius = CLAY_CORNER_RADIUS(10),
                .border = { .color = kBorder, .width = CLAY_BORDER_ALL(1) },
            }) {
                Text("Scroll with the wheel or drag", kText, 15, CLAY_TEXT_WRAP_NONE);
                CLAY(CLAY_ID("ListScroll"), {
                    .layout = {
                        .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_GROW() },
                        .childGap = 6,
                        .layoutDirection = CLAY_TOP_TO_BOTTOM,
                    },
                    .clip = { .vertical = true, .childOffset = Clay_GetScrollOffset() },
                }) {
                    for (int i = 0; i < kRowCount; ++i) {
                        CLAY(CLAY_IDI("ListRow", i), {
                            .layout = {
                                .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_FIXED(34) },
                                .padding = { 10, 10, 0, 0 },
                                .childAlignment = { CLAY_ALIGN_X_LEFT, CLAY_ALIGN_Y_CENTER },
                            },
                            .backgroundColor = Clay_Hovered() ? kPanelHover : Clay_Color{ 24, 27, 38, 255 },
                            .cornerRadius = CLAY_CORNER_RADIUS(6),
                        }) {
                            Text(rowText[i], kText, 13, CLAY_TEXT_WRAP_NONE);
                        }
                    }
                }
            }

            CLAY(CLAY_ID("SidePanel"), {
                .layout = {
                    .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_GROW() },
                    .padding = { 16, 16, 16, 16 },
                    .childGap = 14,
                    .layoutDirection = CLAY_TOP_TO_BOTTOM,
                },
                .backgroundColor = kPanel,
                .cornerRadius = CLAY_CORNER_RADIUS(10),
                .border = { .color = kBorder, .width = CLAY_BORDER_ALL(1) },
            }) {
                CLAY(CLAY_ID("Badge"), {
                    .layout = {
                        .sizing = { CLAY_SIZING_FIT(), CLAY_SIZING_FIT() },
                        .padding = { 8, 8, 4, 4 },
                    },
                    .backgroundColor = kAccent,
                    .cornerRadius = CLAY_CORNER_RADIUS(8),
                    .floating = {
                        .offset = { -10, 10 },
                        .zIndex = 10,
                        .attachPoints = { .element = CLAY_ATTACH_POINT_RIGHT_TOP, .parent = CLAY_ATTACH_POINT_RIGHT_TOP },
                        .attachTo = CLAY_ATTACH_TO_PARENT,
                    },
                }) {
                    Text("FLOATING", { 255, 255, 255, 255 }, 11, CLAY_TEXT_WRAP_NONE);
                }

                Text("Floating badge", kText, 17, CLAY_TEXT_WRAP_NONE);
                Text("The badge in this panel's corner is a floating element attached to the panel's top-right attach point. It does not take part in the column layout.", kMuted, 14);

                CLAY(CLAY_ID("TipButton"), {
                    .layout = {
                        .sizing = { CLAY_SIZING_FIT(), CLAY_SIZING_FIT() },
                        .padding = { 14, 14, 8, 8 },
                        .childAlignment = { CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER },
                    },
                    .backgroundColor = Clay_Hovered() ? Clay_Color{ 128, 108, 255, 255 } : kAccent,
                    .cornerRadius = CLAY_CORNER_RADIUS(8),
                }) {
                    Text("Hover for tooltip", { 255, 255, 255, 255 }, 14, CLAY_TEXT_WRAP_NONE);
                    if (tipHovered) {
                        CLAY(CLAY_ID("Tooltip"), {
                            .layout = {
                                .sizing = { CLAY_SIZING_FIXED(230), CLAY_SIZING_FIT() },
                                .padding = { 10, 10, 8, 8 },
                            },
                            .backgroundColor = Clay_Color{ 12, 14, 20, 255 },
                            .cornerRadius = CLAY_CORNER_RADIUS(8),
                            .border = { .color = kBorder, .width = CLAY_BORDER_ALL(1) },
                            .floating = {
                                .offset = { 0, 8 },
                                .zIndex = 20,
                                .attachPoints = { .element = CLAY_ATTACH_POINT_LEFT_TOP, .parent = CLAY_ATTACH_POINT_LEFT_BOTTOM },
                                .attachTo = CLAY_ATTACH_TO_PARENT,
                            },
                        }) {
                            Text("Floating tooltip attached below the button.", kText, 13);
                        }
                    }
                }
            }
        }
    }
}

} // namespace

int main() {
    return clay_example::Run("Clay Scrolling and Floating", Build);
}
