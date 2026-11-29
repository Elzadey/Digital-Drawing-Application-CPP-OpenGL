#include "MainWindow.h"
#include <Imgui/imgui.h>
#include <vector>
#include <string>

void MainWindow::renderTopBar(int windowWidth,
                              bool& isArabic,
                              AppScreen currentScreen,
                              const std::string& statusMessage,
                              float statusTimer,
                              void (*onGoHome)(void* userData),
                              void (*onSaveWork)(void* userData),
                              void* userData) const {
    const float barHeight = 32.0f;
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(static_cast<float>(windowWidth), barHeight));

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
                             ImGuiWindowFlags_NoResize |
                             ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoScrollbar |
                             ImGuiWindowFlags_NoScrollWithMouse |
                             ImGuiWindowFlags_NoCollapse;

    ImGui::Begin("TopBar", nullptr, flags);

    if (currentScreen != AppScreen::Home) {
        if (ImGui::SmallButton("Home")) {
            if (onGoHome) onGoHome(userData);
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Save Work")) {
            if (onSaveWork) onSaveWork(userData);
        }
        ImGui::SameLine();
    }

    if (statusTimer > 0.0f && !statusMessage.empty()) {
        ImGui::TextUnformatted(statusMessage.c_str());
    }
    else {
        ImGui::TextDisabled(isArabic ? "Paint Studio - Arabic Labels" : "Paint Studio - Ready");
    }

    ImGui::End();
}

void MainWindow::renderCanvasSidebar(int windowWidth,
                                     bool& isArabic,
                                     ToolPanelContext& toolCtx,
                                     ColorPanelContext& colorCtx,
                                     LayerPanelContext& layerCtx) const {
    const float topBarHeight = 32.0f;
    const float panelWidth = 340.0f;
    float xPos = static_cast<float>(windowWidth) - panelWidth;
    if (xPos < 0.0f) xPos = 0.0f;

    float h = static_cast<float>(ImGui::GetIO().DisplaySize.y) - topBarHeight;
    if (h < 300.0f) h = 688.0f;

    ImGui::SetNextWindowPos(ImVec2(xPos, topBarHeight));
    ImGui::SetNextWindowSize(ImVec2(panelWidth, h));

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse;
    ImGui::Begin("Studio Inspector", nullptr, flags);

    if (ImGui::SmallButton(isArabic ? "Switch to EN" : "Switch to AR")) {
        isArabic = !isArabic;
    }
    toolCtx.isArabic = isArabic;
    colorCtx.isArabic = isArabic;
    layerCtx.isArabic = isArabic;

    ImGui::Separator();

    if (ImGui::CollapsingHeader("Tools & Shapes", ImGuiTreeNodeFlags_DefaultOpen)) {
        toolPanel_.render(toolCtx);
    }

    if (ImGui::CollapsingHeader("Color & Fill", ImGuiTreeNodeFlags_DefaultOpen)) {
        colorPanel_.render(colorCtx);
    }

    if (ImGui::CollapsingHeader("Layers & History", ImGuiTreeNodeFlags_DefaultOpen)) {
        layerPanel_.render(layerCtx);
    }

    ImGui::End();
}

void MainWindow::renderColorByNumberPanel(int windowWidth,
                                          ColorByNumberUiContext& cbnCtx) const {
    const float topBarHeight = 32.0f;
    const float panelWidth = 350.0f;
    float xPos = static_cast<float>(windowWidth) - panelWidth;
    if (xPos < 0.0f) xPos = 0.0f;

    float h = static_cast<float>(ImGui::GetIO().DisplaySize.y) - topBarHeight;
    if (h < 300.0f) h = 688.0f;

    ImGui::SetNextWindowPos(ImVec2(xPos, topBarHeight));
    ImGui::SetNextWindowSize(ImVec2(panelWidth, h));

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse;
    ImGui::Begin("Color by Number UI", nullptr, flags);

    ImGui::TextColored(ImVec4(0.98f, 0.75f, 0.25f, 1.0f), "Coloring Studio");
    ImGui::Separator();

    const auto& assets = cbnCtx.cbnEngine.getScannedAssets();
    std::vector<std::string> categories = cbnCtx.cbnEngine.getCategories();

    static int selectedCatIdx = 0;
    static int curGlobalAssetIdx = 0;

    if (ImGui::SmallButton("Rescan Folders")) {
        cbnCtx.cbnEngine.scanExternalGallery("Color_by_Number");
        selectedCatIdx = 0;
        curGlobalAssetIdx = 0;
        if (!cbnCtx.cbnEngine.getScannedAssets().empty()) {
            cbnCtx.cbnEngine.loadTemplate(0);
        }
    }
    ImGui::SameLine();
    ImGui::Text("Folders: %d | Images: %d",
                  static_cast<int>(categories.size()),
                  static_cast<int>(assets.size()));

    if (selectedCatIdx < 0 || selectedCatIdx > static_cast<int>(categories.size())) {
        selectedCatIdx = 0;
    }

    std::vector<const char*> catLabels;
    catLabels.reserve(categories.size() + 1);
    catLabels.push_back("All Folders");
    for (const auto& c : categories) {
        catLabels.push_back(c.c_str());
    }

    ImGui::TextUnformatted("Folder / Category:");
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::Combo("##AllFoldersCombo", &selectedCatIdx, catLabels.data(), static_cast<int>(catLabels.size()))) {
        std::vector<int> indices;
        if (selectedCatIdx == 0) {
            for (int i = 0; i < static_cast<int>(assets.size()); ++i) indices.push_back(i);
        }
        else {
            indices = cbnCtx.cbnEngine.getAssetIndicesFor(categories[selectedCatIdx - 1], "All");
        }
        if (!indices.empty()) {
            curGlobalAssetIdx = indices.front();
            if (cbnCtx.onSelectTemplate) cbnCtx.onSelectTemplate(curGlobalAssetIdx, cbnCtx.userData);
            else cbnCtx.cbnEngine.loadTemplate(curGlobalAssetIdx);
        }
    }

    std::vector<int> visibleIndices;
    if (selectedCatIdx == 0) {
        for (int i = 0; i < static_cast<int>(assets.size()); ++i) visibleIndices.push_back(i);
    }
    else {
        visibleIndices = cbnCtx.cbnEngine.getAssetIndicesFor(categories[selectedCatIdx - 1], "All");
    }

    if (!visibleIndices.empty()) {
        int curPos = 0;
        for (int k = 0; k < static_cast<int>(visibleIndices.size()); ++k) {
            if (visibleIndices[k] == curGlobalAssetIdx) {
                curPos = k;
                break;
            }
        }

        std::vector<const char*> artLabels;
        artLabels.reserve(visibleIndices.size());
        for (int gIdx : visibleIndices) {
            artLabels.push_back(assets[gIdx].title.c_str());
        }

        ImGui::TextUnformatted("Artwork:");
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::Combo("##AllArtworksCombo", &curPos, artLabels.data(), static_cast<int>(artLabels.size()))) {
            curGlobalAssetIdx = visibleIndices[curPos];
            if (cbnCtx.onSelectTemplate) cbnCtx.onSelectTemplate(curGlobalAssetIdx, cbnCtx.userData);
            else cbnCtx.cbnEngine.loadTemplate(curGlobalAssetIdx);
        }
    }
    else {
        ImGui::TextDisabled("Put images inside Color_by_Number/<Folder>/");
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    const CbnTemplate& tpl = cbnCtx.cbnEngine.getTemplate();
    int curSlot = cbnCtx.cbnEngine.getSelectedColorIndex();
    if (curSlot < 1 || curSlot > static_cast<int>(tpl.palette.size())) curSlot = 1;

    Color4 activeCol = !tpl.palette.empty() ? tpl.palette[curSlot - 1] : Color4(0.85f, 0.25f, 0.25f, 1.0f);
    float pickerCol[4] = { activeCol.R, activeCol.G, activeCol.B, 1.0f };

    ImGui::TextUnformatted("Pick Color & Click Inside Black Outlines:");
    ImGui::Spacing();
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::ColorPicker4("##FreeColorPicker", pickerCol, ImGuiColorEditFlags_NoAlpha | ImGuiColorEditFlags_PickerHueBar)) {
        cbnCtx.cbnEngine.setPaletteColor(curSlot, Color4(pickerCol[0], pickerCol[1], pickerCol[2], 1.0f));
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button("Reset Artwork", ImVec2(145.0f, 32.0f))) {
        if (cbnCtx.onResetProgress) cbnCtx.onResetProgress(cbnCtx.userData);
    }
    ImGui::SameLine();
    if (ImGui::Button("Save PNG", ImVec2(145.0f, 32.0f))) {
        if (cbnCtx.onSaveWork) cbnCtx.onSaveWork(cbnCtx.userData);
    }

    ImGui::End();
}
