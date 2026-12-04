#include "ColorTogetherScreen.h"
#include "AppTheme.h"
#include "Icons.h"
#include "ThumbCache.h"
#include <Imgui/imgui.h>
#include <algorithm>
#include <cctype>
#include <string>

namespace ui {

namespace {
    template <class Assets>
    void fillPaths(std::vector<std::string>& paths, const Assets& assets) {
        if (paths.size() == assets.size()) return;
        paths.clear();
        paths.reserve(assets.size());
        for (size_t i = 0; i < assets.size(); ++i) paths.push_back(artworkPath(assets[i]));
    }

    std::string lower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }

    ImU32 tintFor(int i) {
        static const ImU32 tints[6] = {
            IM_COL32(255, 219, 230, 255), IM_COL32(214, 232, 255, 255), IM_COL32(211, 245, 224, 255),
            IM_COL32(235, 222, 255, 255), IM_COL32(255, 235, 205, 255), IM_COL32(217, 245, 247, 255)
        };
        return tints[((i % 6) + 6) % 6];
    }
}

void ColorTogetherScreen::render(AppState& app, int windowWidth, int windowHeight, ColorTogetherContext& ctx) {
    const float W = static_cast<float>(windowWidth);
    const float H = static_cast<float>(windowHeight);

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(W, H));
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::Begin("##ColorTogether", nullptr, flags);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(W, H),
        ImGui::GetColorU32(ImVec4(1.00f, 0.92f, 0.95f, 1)),
        ImGui::GetColorU32(ImVec4(0.89f, 0.93f, 1.00f, 1)),
        ImGui::GetColorU32(ImVec4(0.86f, 0.97f, 0.93f, 1)),
        ImGui::GetColorU32(ImVec4(0.96f, 0.91f, 1.00f, 1)));

    const bool inGallery = (app.current() == Screen::Gallery);
    const ColorByNumberEngine& eng = ctx.cbnEngine;
    const auto& assets = ctx.cbnEngine.getScannedAssets();
    fillPaths(paths_, assets);
    (void)eng;

    std::vector<std::string> cats = ctx.cbnEngine.getCategories();
    if (selectedCategory_ >= static_cast<int>(cats.size())) selectedCategory_ = -1;

    // Header
    ImGui::SetCursorPos(ImVec2(24.0f, 20.0f));
    if (iconButton("##back", Icon::Back, false, 46.0f, inGallery ? "Back to categories" : "Back to home")) {
        if (inGallery) {
            search_[0] = '\0';
            app.navigate(Screen::ColorTogether);
        }
        else {
            app.navigate(Screen::Home);
        }
    }

    std::string title = "Pick a category";
    std::string subtitle = std::to_string(assets.size()) + " pictures";
    if (inGallery) {
        title = (selectedCategory_ >= 0) ? cats[selectedCategory_] : std::string("All pictures");
    }
    {
        const float size = 34.0f;
        const ImVec2 ts = theme::displaySize(size, title.c_str());
        theme::displayText(dl, ImVec2((W - ts.x) * 0.5f, 14.0f), size, theme::U32(theme::Ink), title.c_str());
        const ImVec2 ss = ImGui::GetFont()->CalcTextSizeA(16.0f, 10000.0f, 0.0f, subtitle.c_str());
        dl->AddText(ImGui::GetFont(), 16.0f, ImVec2((W - ss.x) * 0.5f, 14.0f + ts.y + 2.0f),
                    theme::U32(theme::InkSoft), subtitle.c_str());
    }

    // Header actions
    if (inGallery) {
        ImGui::SetCursorPos(ImVec2(W - 300.0f, 26.0f));
        ImGui::SetNextItemWidth(270.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(14.0f, 10.0f));
        ImGui::InputTextWithHint("##search", "Search pictures...", search_, sizeof(search_));
        ImGui::PopStyleVar();
    }
    else {
        ImGui::SetCursorPos(ImVec2(W - 160.0f, 24.0f));
        if (theme::secondaryButton("Rescan", ImVec2(130.0f, 42.0f))) {
            ctx.cbnEngine.scanExternalGallery("Color_by_Number");
            invalidateArtworkIndex();
            paths_.clear();
        }
    }

    // Body
    ImGui::SetCursorPos(ImVec2(0.0f, 96.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::BeginChild("##ctBody", ImVec2(W, H - 96.0f), false);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    ImGui::Dummy(ImVec2(1, 6));
    ImGui::Indent(32.0f);
    const float availW = ImGui::GetContentRegionAvail().x - 32.0f;
    if (inGallery) renderGallery(app, ctx, availW);
    else renderCategories(app, ctx, availW);
    ImGui::Dummy(ImVec2(1, 40));
    ImGui::EndChild();

    ImGui::End();
    ImGui::PopStyleVar(2);
}

void ColorTogetherScreen::renderCategories(AppState& app, ColorTogetherContext& ctx, float availW) {
    const auto& assets = ctx.cbnEngine.getScannedAssets();
    std::vector<std::string> cats = ctx.cbnEngine.getCategories();

    if (assets.empty() && cats.empty()) {
        ImGui::TextColored(theme::InkSoft, "No artwork found. Put images inside Color_by_Number/<Folder>/ and press Rescan.");
        return;
    }

    const float gap = 22.0f;
    const int cols = std::max(1, static_cast<int>((availW + gap) / (270.0f + gap)));
    const float tileW = (availW - gap * static_cast<float>(cols - 1)) / static_cast<float>(cols);
    const ImVec2 size(tileW, tileW * 0.78f);
    const int total = static_cast<int>(cats.size()) + 1;   // first tile = all pictures

    for (int idx = 0; idx < total; ++idx) {
        if (idx % cols != 0) ImGui::SameLine(0, gap);

        const bool isAll = (idx == 0);
        std::string name = isAll ? std::string("All pictures") : cats[idx - 1];
        std::string cover;
        int count = 0;
        if (isAll) {
            count = static_cast<int>(assets.size());
            if (!paths_.empty()) cover = paths_[paths_.size() / 2];
        }
        else {
            std::vector<int> ids = ctx.cbnEngine.getAssetIndicesFor(cats[idx - 1], "All");
            count = static_cast<int>(ids.size());
            if (!ids.empty() && ids.front() >= 0 && ids.front() < static_cast<int>(paths_.size())) {
                cover = paths_[ids.front()];
            }
        }
        const std::string badge = std::to_string(count) + (count == 1 ? " picture" : " pictures");

        TileOptions o;
        o.cover = true;
        o.tint = tintFor(idx);
        o.badge = badge.c_str();
        o.label = name.c_str();
        const std::string id = "cat" + std::to_string(idx);
        if (imageTile(id.c_str(), size, cover, o) == 1) {
            selectedCategory_ = isAll ? -1 : (idx - 1);
            search_[0] = '\0';
            app.navigate(Screen::Gallery);
        }
    }
}

void ColorTogetherScreen::renderGallery(AppState& app, ColorTogetherContext& ctx, float availW) {
    (void)app;
    const auto& assets = ctx.cbnEngine.getScannedAssets();
    std::vector<std::string> cats = ctx.cbnEngine.getCategories();

    std::vector<int> indices;
    if (selectedCategory_ < 0) {
        for (int i = 0; i < static_cast<int>(assets.size()); ++i) indices.push_back(i);
    }
    else {
        indices = ctx.cbnEngine.getAssetIndicesFor(cats[selectedCategory_], "All");
    }

    const std::string needle = lower(search_);
    std::vector<int> shown;
    for (int g : indices) {
        if (g < 0 || g >= static_cast<int>(assets.size())) continue;
        if (!needle.empty() && lower(assets[g].title).find(needle) == std::string::npos) continue;
        shown.push_back(g);
    }

    if (shown.empty()) {
        ImGui::TextColored(theme::InkSoft, "No pictures match.");
        return;
    }

    const float gap = 20.0f;
    const int cols = std::max(1, static_cast<int>((availW + gap) / (230.0f + gap)));
    const float tileW = (availW - gap * static_cast<float>(cols - 1)) / static_cast<float>(cols);
    const ImVec2 size(tileW, tileW * 1.02f);

    for (int k = 0; k < static_cast<int>(shown.size()); ++k) {
        if (k % cols != 0) ImGui::SameLine(0, gap);
        const int g = shown[k];

        const std::string label = assets[g].title;
        TileOptions o;
        o.cover = false;           // show the whole page, not cropped
        o.rounding = 20.0f;
        o.tint = tintFor(g);
        o.label = label.c_str();
        const std::string id = "art" + std::to_string(g);
        if (imageTile(id.c_str(), size, paths_[g], o) == 1 && ctx.onOpenDrawing) {
            ctx.onOpenDrawing(g, ctx.userData);
        }
    }
}

} // namespace ui
