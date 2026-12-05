#include "ColorTogetherScreen.h"
#include "AppTheme.h"
#include "Icons.h"
#include "ThumbCache.h"
#include <Imgui/imgui.h>
#include <algorithm>
#include <cctype>
#include <sstream>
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
    theme::doodleBackground(dl, ImVec2(0, 0), ImVec2(W, H));

    const bool inGallery = (app.current() == Screen::Gallery);
    const auto& assets = ctx.cbnEngine.getScannedAssets();
    fillPaths(paths_, assets);

    std::vector<std::string> cats = ctx.cbnEngine.getCategories();
    if (selectedCategory_ >= static_cast<int>(cats.size())) selectedCategory_ = -1;

    // ---- header (back, tilted word tags, pills, player chip) --------------
    std::vector<std::string> words;
    int total = static_cast<int>(assets.size());
    if (!inGallery) {
        words = { "Pick", "a", "category" };
    }
    else {
        std::string name = (selectedCategory_ >= 0) ? cats[selectedCategory_] : std::string("All pictures");
        std::istringstream iss(name);
        std::string w;
        while (iss >> w && words.size() < 4) words.push_back(w);
        if (words.empty()) words.push_back("Pictures");
        if (selectedCategory_ >= 0) {
            total = static_cast<int>(ctx.cbnEngine.getAssetIndicesFor(cats[selectedCategory_], "All").size());
        }
    }
    std::vector<const char*> wp;
    for (const auto& s : words) wp.push_back(s.c_str());

    const std::string countText = std::to_string(total) + (total == 1 ? " picture" : " pictures");
    const UserSession& sess = app.session();
    float headerH = 150.0f;
    if (theme::pageHeader(dl, windowWidth, wp.data(), static_cast<int>(wp.size()),
                          playModeName(app.playMode), countText.c_str(),
                          sess.displayName.c_str(), sess.avatar, &headerH)) {
        if (inGallery) {
            search_[0] = '\0';
            app.navigate(Screen::ColorTogether);
        }
        else {
            app.navigate(Screen::Login);
        }
    }

    // ---- body ---------------------------------------------------------------
    ImGui::SetCursorScreenPos(ImVec2(0, headerH));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::BeginChild("##ctBody", ImVec2(W, H - headerH), false);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    ImGui::Dummy(ImVec2(1, 22));
    ImGui::Indent(40.0f);
    const float availW = ImGui::GetContentRegionAvail().x - 40.0f;

    if (inGallery) renderGallery(app, ctx, availW);
    else renderCategories(app, ctx, availW);

    ImGui::Dummy(ImVec2(1, 60));
    ImGui::EndChild();
    ImGui::End();
    ImGui::PopStyleVar(2);
}

void ColorTogetherScreen::renderCategories(AppState& app, ColorTogetherContext& ctx, float availW) {
    const auto& assets = ctx.cbnEngine.getScannedAssets();
    std::vector<std::string> cats = ctx.cbnEngine.getCategories();

    // small Rescan button, right aligned
    {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + availW - 150.0f);
        if (theme::stickerButton("##rescan", ImVec2(150.0f, 42.0f), "Rescan", IM_COL32(255, 255, 255, 255), 18.0f)) {
            ctx.cbnEngine.scanExternalGallery("Color_by_Number");
            invalidateArtworkIndex();
            paths_.clear();
        }
        ImGui::Dummy(ImVec2(1, 6));
    }

    if (assets.empty() && cats.empty()) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        theme::sticker(dl, p, ImVec2(p.x + std::min(availW, 700.0f), p.y + 90.0f), IM_COL32(255, 255, 255, 255), 20.0f, 5.0f, 3.0f);
        dl->AddText(ImGui::GetFont(), 18.0f, ImVec2(p.x + 24.0f, p.y + 30.0f), theme::U32(theme::Ink),
                    "No artwork found. Put images inside Color_by_Number/<Folder>/ and press Rescan.");
        ImGui::Dummy(ImVec2(availW, 110.0f));
        return;
    }

    const float gap = 30.0f;
    const int cols = std::max(1, static_cast<int>((availW + gap) / (250.0f + gap)));
    const float cardW = (availW - gap * static_cast<float>(cols - 1)) / static_cast<float>(cols);
    const ImVec2 size(cardW, cardW * 1.0f);
    const int totalTiles = static_cast<int>(cats.size()) + 1;   // first = all pictures

    for (int idx = 0; idx < totalTiles; ++idx) {
        if (idx % cols != 0) ImGui::SameLine(0, gap);
        else if (idx > 0) ImGui::Dummy(ImVec2(1, 8));

        const bool isAll = (idx == 0);
        const std::string name = isAll ? std::string("All pictures") : cats[idx - 1];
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
        o.angle = tileAngle(idx);
        o.pin = tilePin(idx);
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

    ImGui::SetNextItemWidth(std::min(340.0f, availW));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(14.0f, 10.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 3.0f);
    ImGui::InputTextWithHint("##search", "Search pictures...", search_, sizeof(search_));
    ImGui::PopStyleVar(2);
    ImGui::Dummy(ImVec2(1, 14));

    const std::string needle = lower(search_);
    std::vector<int> shown;
    for (int g : indices) {
        if (g < 0 || g >= static_cast<int>(assets.size())) continue;
        if (!needle.empty() && lower(assets[g].title).find(needle) == std::string::npos) continue;
        shown.push_back(g);
    }

    if (shown.empty()) {
        ImGui::TextColored(theme::Ink, "No pictures match.");
        return;
    }

    const float gap = 30.0f;
    const int cols = std::max(1, static_cast<int>((availW + gap) / (240.0f + gap)));
    const float cardW = (availW - gap * static_cast<float>(cols - 1)) / static_cast<float>(cols);
    const ImVec2 size(cardW, cardW * 1.08f);

    for (int k = 0; k < static_cast<int>(shown.size()); ++k) {
        if (k % cols != 0) ImGui::SameLine(0, gap);
        else if (k > 0) ImGui::Dummy(ImVec2(1, 8));
        const int g = shown[k];

        const std::string label = assets[g].title;
        TileOptions o;
        o.cover = false;           // show the whole page, not cropped
        o.angle = tileAngle(k);
        o.pin = tilePin(k);
        o.tint = tintFor(g);
        o.label = label.c_str();
        const std::string id = "art" + std::to_string(g);
        if (imageTile(id.c_str(), size, paths_[g], o) == 1 && ctx.onOpenDrawing) {
            ctx.onOpenDrawing(g, ctx.userData);
        }
    }
}

} // namespace ui
