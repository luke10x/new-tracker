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

void Card(int index, const char *title, const char *body) {
    CLAY(CLAY_IDI("Card", index), {
        .layout = {
            .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_FIT() },
            .padding = { 14, 14, 14, 14 },
            .childGap = 8,
            .layoutDirection = CLAY_TOP_TO_BOTTOM,
        },
        .backgroundColor = Clay_Hovered() ? kPanelHover : kPanel,
        .cornerRadius = CLAY_CORNER_RADIUS(10),
        .border = { .color = kBorder, .width = CLAY_BORDER_ALL(1) },
    }) {
        Text(title, kText, 17, CLAY_TEXT_WRAP_NONE);
        Text(body, kMuted, 14);
    }
}

void AlignRow(int index, const char *label, Clay_LayoutAlignmentX alignX) {
    CLAY(CLAY_IDI("AlignRow", index), {
        .layout = {
            .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_FIXED(34) },
            .padding = { 8, 8, 0, 0 },
            .childAlignment = { alignX, CLAY_ALIGN_Y_CENTER },
            .layoutDirection = CLAY_LEFT_TO_RIGHT,
        },
        .backgroundColor = kPanel,
        .cornerRadius = CLAY_CORNER_RADIUS(6),
    }) {
        CLAY(CLAY_IDI("AlignBox", index), {
            .layout = {
                .sizing = { CLAY_SIZING_FIT(), CLAY_SIZING_FIT() },
                .padding = { 10, 10, 4, 4 },
            },
            .backgroundColor = kAccent,
            .cornerRadius = CLAY_CORNER_RADIUS(6),
        }) {
            Text(label, { 255, 255, 255, 255 }, 13, CLAY_TEXT_WRAP_NONE);
        }
    }
}

void Build(const clay_example::Input &input) {
    static bool expanded = false;
    static bool prevDown = false;
    static int clicks = 0;
    static char clickText[64];

    const bool clicked = input.pointerDown && !prevDown && Clay_PointerOver(CLAY_ID("ToggleButton"));
    if (clicked) {
        expanded = !expanded;
        ++clicks;
    }
    prevDown = input.pointerDown;
    std::snprintf(clickText, sizeof(clickText), "Button clicks: %d", clicks);

    CLAY(CLAY_ID("Root"), {
        .layout = {
            .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_GROW() },
            .padding = { 20, 20, 20, 20 },
            .childGap = 16,
            .layoutDirection = CLAY_TOP_TO_BOTTOM,
        },
        .backgroundColor = kBg,
    }) {
        Text("Layout, sizing, and hover", kText, 26, CLAY_TEXT_WRAP_NONE);
        Text("Cards use GROW sizing with padding, gaps, borders, and corner radius. Hover a card to see Clay_Hovered() change its background.", kMuted, 14);

        CLAY(CLAY_ID("Cards"), {
            .layout = {
                .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_FIT() },
                .childGap = 12,
                .layoutDirection = CLAY_LEFT_TO_RIGHT,
            },
        }) {
            Card(0, "Grow", "This card grows to share the row width with its siblings.");
            Card(1, "Wrap", "Body text wraps on word boundaries inside the card padding.");
            Card(2, "Hover", "Clay_Hovered() is true while the pointer is over this card.");
        }

        Text("Child alignment", kText, 17, CLAY_TEXT_WRAP_NONE);
        AlignRow(0, "LEFT", CLAY_ALIGN_X_LEFT);
        AlignRow(1, "CENTER", CLAY_ALIGN_X_CENTER);
        AlignRow(2, "RIGHT", CLAY_ALIGN_X_RIGHT);

        Text("Sizing modes", kText, 17, CLAY_TEXT_WRAP_NONE);
        CLAY(CLAY_ID("SizingRow"), {
            .layout = {
                .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_FIXED(40) },
                .childGap = 8,
                .layoutDirection = CLAY_LEFT_TO_RIGHT,
            },
        }) {
            CLAY(CLAY_ID("SizeFit"), {
                .layout = { .sizing = { CLAY_SIZING_FIT(), CLAY_SIZING_GROW() }, .padding = { 12, 12, 0, 0 }, .childAlignment = { CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER } },
                .backgroundColor = kPanel,
                .cornerRadius = CLAY_CORNER_RADIUS(6),
            }) { Text("FIT", kText, 13, CLAY_TEXT_WRAP_NONE); }
            CLAY(CLAY_ID("SizeFixed"), {
                .layout = { .sizing = { CLAY_SIZING_FIXED(140), CLAY_SIZING_GROW() }, .childAlignment = { CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER } },
                .backgroundColor = kPanel,
                .cornerRadius = CLAY_CORNER_RADIUS(6),
            }) { Text("FIXED 140", kText, 13, CLAY_TEXT_WRAP_NONE); }
            CLAY(CLAY_ID("SizeGrow"), {
                .layout = { .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_GROW() }, .childAlignment = { CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER } },
                .backgroundColor = kAccent,
                .cornerRadius = CLAY_CORNER_RADIUS(6),
            }) { Text("GROW", { 255, 255, 255, 255 }, 13, CLAY_TEXT_WRAP_NONE); }
        }

        CLAY(CLAY_ID("ButtonRow"), {
            .layout = {
                .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_FIT() },
                .childGap = 12,
                .childAlignment = { CLAY_ALIGN_X_LEFT, CLAY_ALIGN_Y_CENTER },
                .layoutDirection = CLAY_LEFT_TO_RIGHT,
            },
        }) {
            CLAY(CLAY_ID("ToggleButton"), {
                .layout = {
                    .sizing = { CLAY_SIZING_FIT(), CLAY_SIZING_FIT() },
                    .padding = { 14, 14, 8, 8 },
                    .childAlignment = { CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER },
                },
                .backgroundColor = Clay_Hovered() ? Clay_Color{ 128, 108, 255, 255 } : kAccent,
                .cornerRadius = CLAY_CORNER_RADIUS(8),
            }) {
                Text(expanded ? "Hide details" : "Show details", { 255, 255, 255, 255 }, 14, CLAY_TEXT_WRAP_NONE);
            }
            Text(clickText, kMuted, 14, CLAY_TEXT_WRAP_NONE);
        }

        if (expanded) {
            CLAY(CLAY_ID("Details"), {
                .layout = {
                    .sizing = { CLAY_SIZING_GROW(), CLAY_SIZING_FIT() },
                    .padding = { 14, 14, 14, 14 },
                },
                .backgroundColor = kPanel,
                .cornerRadius = CLAY_CORNER_RADIUS(10),
                .border = { .color = kBorder, .width = CLAY_BORDER_ALL(1) },
            }) {
                Text("Clay_PointerOver() detected the click on the button, and this panel is only declared while expanded. Layout is rebuilt every frame, so conditional UI is just an if statement.", kMuted, 14);
            }
        }
    }
}

} // namespace

int main() {
    return clay_example::Run("Clay Layout and Hover", Build);
}
