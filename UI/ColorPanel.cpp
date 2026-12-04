#include "ColorPanel.h"
#include <Imgui/imgui.h>

void ColorPanel::render(ColorPanelContext& ctx) const {
    if (ImGui::CollapsingHeader("Colors & Palette", ImGuiTreeNodeFlags_DefaultOpen)) {
        Color4 active = ctx.colorManager.getActiveColor();
        Color4 bg = ctx.colorManager.getBackgroundColor();

        if (ImGui::ColorEdit4("Active Color", &active.R)) {
            ctx.colorManager.setActiveColor(active);
        }
        if (ImGui::ColorEdit4("Background", &bg.R)) {
            ctx.colorManager.setBackgroundColor(bg);
        }
        if (ImGui::SmallButton("Swap Active / Prev")) {
            ctx.colorManager.swapColors();
        }

        const std::vector<PaletteSwatch>& palette = ctx.colorManager.getPalette();
        for (size_t i = 0; i < palette.size(); ++i) {
            if (i > 0) ImGui::SameLine();
            ImGui::PushID(static_cast<int>(i));
            if (ImGui::SmallButton(palette[i].name.c_str())) {
                ctx.colorManager.selectSwatch(static_cast<int>(i), true, ctx.isEraserMode);
            }
            ImGui::PopID();
        }
    }

    if (ImGui::CollapsingHeader("Flood Fill & Pattern", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderInt("Tolerance", &ctx.fillOptions.tolerance, 0, 120);
        ImGui::Checkbox("Contiguous", &ctx.fillOptions.contiguous);
        ImGui::SameLine();
        ImGui::Checkbox("8-Connected", &ctx.fillOptions.eightConnected);

        ImGui::Checkbox("Anti-Gap Fill", &ctx.fillOptions.antiGapFill);
        ImGui::SameLine();
        ImGui::Checkbox("Alpha Lock", &ctx.fillOptions.alphaLock);

        const char* patternNames[] = { "None", "Checkerboard", "Stripes", "Dots" };
        int patIdx = static_cast<int>(ctx.fillOptions.pattern);
        if (ImGui::Combo("Pattern", &patIdx, patternNames, 4)) {
            ctx.fillOptions.pattern = static_cast<PatternType>(patIdx);
        }
        if (ctx.fillOptions.pattern != PatternType::None) {
            ImGui::SliderInt("Pattern Scale", &ctx.fillOptions.patternScale, 2, 32);
        }

        if (ImGui::Button("Solid Fill") && ctx.onSolidFill) {
            ctx.onSolidFill(ctx.userData);
        }
        ImGui::SameLine();
        if (ImGui::Button("Replace Color") && ctx.onReplaceColor) {
            ctx.onReplaceColor(ctx.userData);
        }
    }

    if (ImGui::CollapsingHeader("Gradient System")) {
        const char* gradNames[] = { "Linear", "Radial", "Angular", "Reflected", "Multi-Color" };
        int gIdx = static_cast<int>(ctx.gradientSettings.type);
        if (ImGui::Combo("Gradient Type", &gIdx, gradNames, 5)) {
            ctx.gradientSettings.type = static_cast<GradientType>(gIdx);
        }

        ImGui::SliderFloat("Start X", &ctx.gradientSettings.startX, 0.0f, 1.0f);
        ImGui::SliderFloat("Start Y", &ctx.gradientSettings.startY, 0.0f, 1.0f);
        ImGui::SliderFloat("End X", &ctx.gradientSettings.endX, 0.0f, 1.0f);
        ImGui::SliderFloat("End Y", &ctx.gradientSettings.endY, 0.0f, 1.0f);

        if (ctx.gradientSettings.stops.size() >= 1) {
            ImGui::ColorEdit4("Stop 0", &ctx.gradientSettings.stops[0].color.R);
        }
        if (ctx.gradientSettings.stops.size() >= 2) {
            ImGui::ColorEdit4("Stop 1", &ctx.gradientSettings.stops[1].color.R);
        }
        if (ctx.gradientSettings.stops.size() >= 3) {
            ImGui::ColorEdit4("Stop 2", &ctx.gradientSettings.stops[2].color.R);
        }

        if (ImGui::Button("Apply Gradient") && ctx.onApplyGradient) {
            ctx.onApplyGradient(ctx.userData);
        }
    }
}