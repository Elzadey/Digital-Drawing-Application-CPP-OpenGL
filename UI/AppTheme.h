#pragma once

#include <Imgui/imgui.h>

namespace ui {
namespace theme {

// Sticker-style palette: ink outlines, hard shadows, sky blue and sunny yellow.
static const ImVec4 Sky      = ImVec4(0.357f, 0.753f, 1.000f, 1.0f);   // #5BC0FF
static const ImVec4 Pale     = ImVec4(0.902f, 0.961f, 1.000f, 1.0f);   // #E6F5FF
static const ImVec4 Cream    = ImVec4(1.000f, 0.953f, 0.769f, 1.0f);   // #FFF3C4
static const ImVec4 Yellow   = ImVec4(1.000f, 0.788f, 0.235f, 1.0f);   // #FFC93C
static const ImVec4 Coral    = ImVec4(0.969f, 0.420f, 0.345f, 1.0f);   // #F76B58
static const ImVec4 Teal     = ImVec4(0.243f, 0.757f, 0.753f, 1.0f);   // #3EC1C0
static const ImVec4 Violet   = ImVec4(0.435f, 0.259f, 0.851f, 1.0f);   // #6F42D9
static const ImVec4 Pink     = ImVec4(1.000f, 0.561f, 0.694f, 1.0f);   // #FF8FB1
static const ImVec4 Ink      = ImVec4(0.122f, 0.078f, 0.396f, 1.0f);   // #1F1465
static const ImVec4 InkSoft  = ImVec4(0.357f, 0.329f, 0.565f, 1.0f);   // #5B5490
static const ImVec4 Accent   = ImVec4(0.435f, 0.259f, 0.851f, 1.0f);
static const ImVec4 AccentHot = ImVec4(0.520f, 0.360f, 0.920f, 1.0f);
static const ImVec4 White    = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

inline ImU32 U32(const ImVec4& c) { return ImGui::ColorConvertFloat4ToU32(c); }

// Call once after ImGui::CreateContext(), before the backends are initialised.
// Optional: put Fredoka.ttf (titles) and Nunito.ttf (body) in a "fonts" folder
// next to the exe for the exact web look; otherwise Segoe UI is used.
void loadFonts(float basePx = 18.0f);
void apply();

ImFont* displayFont();
ImVec2 displaySize(float size, const char* text);
void displayText(ImDrawList* dl, ImVec2 pos, float size, ImU32 col, const char* text);
void heading(const char* text, float size, const ImVec4& col);

// ---- sticker drawing -------------------------------------------------------
// Box with ink border and a hard shadow underneath.
void sticker(ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 fill,
             float radius = 18.0f, float shadow = 5.0f, float border = 3.0f);
// Clickable sticker button (label centred, bold display font). Reacts to hover/press.
bool stickerButton(const char* id, ImVec2 size, const char* label, ImU32 fill,
                   float fontSize = 20.0f);
// White text with a thick ink outline and a drop shadow (big titles).
void outlinedText(ImDrawList* dl, ImVec2 pos, float size, ImU32 fill, const char* text, float outline = 3.0f);

// Rotates everything drawn between rotBegin() and rotEnd() around `center`.
int rotBegin(ImDrawList* dl);
void rotEnd(ImDrawList* dl, int firstVertex, ImVec2 center, float radians);

// Row of tilted word boxes (white, yellow, coral, teal, pink...). Centered on topCenter.x.
// Returns the height used.
float wordTags(ImDrawList* dl, ImVec2 topCenter, const char* const* words, int count, float size);

// Sky-blue page background with scattered white doodles.
void doodleBackground(ImDrawList* dl, ImVec2 a, ImVec2 b);

// Page header: round back button, word-tag title, info pills, player chip.
// Returns true when Back was clicked; *headerHeight receives the height used.
bool pageHeader(ImDrawList* dl, int width, const char* const* words, int wordCount,
                const char* pillA, const char* pillB, const char* playerName, int avatar,
                float* headerHeight);

bool primaryButton(const char* label, ImVec2 size = ImVec2(0, 0));
bool secondaryButton(const char* label, ImVec2 size = ImVec2(0, 0));
void centeredText(const char* text, const ImVec4& color);

} // namespace theme
} // namespace ui
