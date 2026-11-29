#pragma once

#include "../Color4.h"
#include "../Engines/ColorManagementEngine/ColorManagementEngine.h"
#include "../Engines/ColoringEngine/ColoringEngine.h"

struct ColorPanelContext {
    bool isArabic;
    ColorManagementEngine& colorManager;
    FillOptions& fillOptions;
    GradientSettings& gradientSettings;
    bool isEraserMode;

    void (*onSolidFill)(void* userData);
    void (*onReplaceColor)(void* userData);
    void (*onApplyGradient)(void* userData);
    void* userData;
};

class ColorPanel {
public:
    void render(ColorPanelContext& ctx) const;
};
