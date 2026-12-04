#pragma once

#include <Imgui/imgui.h>

namespace ui {
namespace theme {

// Soft pastel palette used across the whole app.
static const ImVec4 Accent     = ImVec4(0.42f, 0.36f, 0.91f, 1.0f); // violet
static const ImVec4 AccentHot  = ImVec4(0.52f, 0.46f, 0.96f, 1.0f);
static const ImVec4 Pink       = ImVec4(1.00f, 0.82f, 0.88f, 1.0f);
static const ImVec4 Blue       = ImVec4(0.78f, 0.88f, 1.00f, 1.0f);
static const ImVec4 Mint       = ImVec4(0.80f, 0.96f, 0.88f, 1.0f);
static const ImVec4 Cream      = ImVec4(0.98f, 0.97f, 0.95f, 1.0f);
static const ImVec4 Ink        = ImVec4(0.15f, 0.15f, 0.22f, 1.0f);
static const ImVec4 InkSoft    = ImVec4(0.42f, 0.43f, 0.52f, 1.0f);

inline ImU32 U32(const ImVec4& c) { return ImGui::ColorConvertFloat4ToU32(c); }

// Call once after ImGui::CreateContext(), before the backends are initialised.
void loadFonts(float basePx = 18.0f);
// Call once after loadFonts().
void apply();

// Large bold font (falls back to the default font when no TTF was found).
ImFont* displayFont();
ImVec2 displaySize(float size, const char* text);
void displayText(ImDrawList* dl, ImVec2 pos, float size, ImU32 col, const char* text);
// Layout-aware big heading (advances the cursor).
void heading(const char* text, float size, const ImVec4& col);

bool primaryButton(const char* label, ImVec2 size = ImVec2(0, 0));
bool secondaryButton(const char* label, ImVec2 size = ImVec2(0, 0));
void centeredText(const char* text, const ImVec4& color);

} // namespace theme
} // namespace ui
