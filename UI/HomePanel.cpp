#include "HomePanel.h"
#include <Imgui/imgui.h>

void HomePanel::render(int windowWidth, int windowHeight, HomePanelContext& ctx) const {
    const float topBarHeight = 32.0f;
    ImGui::SetNextWindowPos(ImVec2(0.0f, topBarHeight));
    ImGui::SetNextWindowSize(ImVec2(static_cast<float>(windowWidth),
                                   static_cast<float>(windowHeight) - topBarHeight));

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
                             ImGuiWindowFlags_NoResize |
                             ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoCollapse;

    ImGui::Begin("Home Studio", nullptr, flags);

    ImGui::TextColored(ImVec4(0.35f, 0.78f, 1.0f, 1.0f), "Welcome to Paint Studio");
    ImGui::SameLine(static_cast<float>(windowWidth) - 150.0f);
    if (ImGui::SmallButton(ctx.isArabic ? "Arabic Mode" : "Standard Mode")) {
        ctx.isArabic = !ctx.isArabic;
    }

    ImGui::TextWrapped("Choose how you want to create today, and check your saved works below.");
    ImGui::Separator();
    ImGui::Spacing();

    float availW = ImGui::GetContentRegionAvail().x;
    float cardW = (availW - 16.0f) * 0.5f;
    if (cardW < 240.0f) cardW = availW;

    ImGui::BeginChild("FreeCanvasCard", ImVec2(cardW, 145.0f), true);
    ImGui::TextColored(ImVec4(0.30f, 0.90f, 0.55f, 1.0f), "1. Free Canvas");
    ImGui::TextWrapped("Draw with brushes, shapes, symmetry, layers, flood fill, gradients, and undo/redo.");
    ImGui::Spacing();
    if (ImGui::Button("Open Free Canvas", ImVec2(-1.0f, 38.0f))) {
        if (ctx.onOpenFreeCanvas) ctx.onOpenFreeCanvas(ctx.userData);
    }
    ImGui::EndChild();

    if (availW >= 500.0f) {
        ImGui::SameLine();
    }

    ImGui::BeginChild("CbnCard", ImVec2(cardW, 145.0f), true);
    ImGui::TextColored(ImVec4(0.98f, 0.75f, 0.25f, 1.0f), "2. Color by Number");
    ImGui::TextWrapped("Color numbered scenes step by step until each color is complete.");

    const char* tplItems[] = {
        "Cozy Porch & Garden",
        "Space Rocket Adventure",
        "Garden Butterfly"
    };
    int curTpl = ctx.selectedCbnTemplate;
    if (curTpl < 0 || curTpl > 2) curTpl = 0;

    ImGui::SetNextItemWidth(cardW - 110.0f);
    if (ImGui::Combo("##HomeCbnTemplate", &curTpl, tplItems, 3)) {
        ctx.selectedCbnTemplate = curTpl;
    }
    ImGui::SameLine();
    ImGui::TextUnformatted("Scene");

    if (ImGui::Button("Start Color by Number", ImVec2(-1.0f, 34.0f))) {
        if (ctx.onOpenColorByNumber) ctx.onOpenColorByNumber(curTpl, ctx.userData);
    }
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::TextColored(ImVec4(0.95f, 0.85f, 0.35f, 1.0f), "Recent & Saved Works");
    ImGui::TextUnformatted("Saved folder: SavedWorks\\");
    ImGui::Spacing();

    ImGui::BeginChild("RecentWorksList", ImVec2(-1.0f, -1.0f), true);
    if (ctx.recentWorks.empty()) {
        ImGui::TextDisabled("No saved artworks yet. Save a work from Free Canvas or Color by Number.");
    }
    else {
        for (int i = static_cast<int>(ctx.recentWorks.size()) - 1; i >= 0; --i) {
            const WorkItem& w = ctx.recentWorks[i];
            ImGui::PushID(i);
            ImGui::Text("[%s] %s", w.modeLabel.c_str(), w.title.c_str());
            ImGui::TextDisabled("Path: %s", w.filePath.c_str());
            if (ImGui::SmallButton("Open / Info")) {
                if (ctx.onOpenSavedWork) ctx.onOpenSavedWork(i, ctx.userData);
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("Remove")) {
                if (ctx.onRemoveWork) ctx.onRemoveWork(i, ctx.userData);
            }
            ImGui::Separator();
            ImGui::PopID();
        }
    }
    ImGui::EndChild();

    ImGui::End();
}