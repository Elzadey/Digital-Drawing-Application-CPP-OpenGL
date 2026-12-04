#pragma once

#include <string>
#include <vector>
#include "AppState.h"
#include "../Engines/ColorByNumberEngine/ColorByNumberEngine.h"

namespace ui {

struct ColorTogetherContext {
    ColorByNumberEngine& cbnEngine;
    // Called when the user picks a drawing; globalAssetIdx indexes getScannedAssets().
    void (*onOpenDrawing)(int globalAssetIdx, void* userData);
    void* userData;
};

// Handles both Screen::ColorTogether (categories) and Screen::Gallery (drawings),
// showing the real pictures from Color_by_Number/.
class ColorTogetherScreen {
public:
    void render(AppState& app, int windowWidth, int windowHeight, ColorTogetherContext& ctx);

private:
    void renderCategories(AppState& app, ColorTogetherContext& ctx, float availW);
    void renderGallery(AppState& app, ColorTogetherContext& ctx, float availW);

    int selectedCategory_ = -1;   // -1 = all drawings, otherwise index into getCategories()
    char search_[64] = "";
    std::vector<std::string> paths_;   // image path per global asset index
};

} // namespace ui
