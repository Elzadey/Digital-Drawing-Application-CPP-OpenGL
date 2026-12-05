#include "HomeScreen.h"
#include "AppTheme.h"
#include "Icons.h"
#include "ThumbCache.h"
#include <Imgui/imgui.h>
#include <algorithm>
#include <string>

namespace ui {

void HomeScreen::render(AppState& app, int windowWidth, int windowHeight, HomeContext& ctx) {
    const float W = static_cast<float>(windowWidth);
    const float H = static_cast<float>(windowHeight);

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(W, H));
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::Begin("##MyPictures", nullptr, flags);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    theme::doodleBackground(dl, ImVec2(0, 0), ImVec2(W, H));

    static const char* words[2] = { "My", "pictures" };
    const std::string count = std::to_string(ctx.recentWorks.size()) +
                              (ctx.recentWorks.size() == 1 ? " picture" : " pictures");
    float headerH = 150.0f;
    const UserSession& s = app.session();
    if (theme::pageHeader(dl, windowWidth, words, 2, "Saved on this computer", count.c_str(),
                          s.displayName.c_str(), s.avatar, &headerH)) {
        app.navigate(Screen::Login);
    }

    ImGui::SetCursorScreenPos(ImVec2(0, headerH));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::BeginChild("##picsBody", ImVec2(W, H - headerH), false);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    ImGui::Dummy(ImVec2(1, 18));
    ImGui::Indent(40.0f);
    const float availW = ImGui::GetContentRegionAvail().x - 40.0f;

    if (ctx.recentWorks.empty()) {
        ImDrawList* cdl = ImGui::GetWindowDrawList();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float bw = std::min(560.0f, availW);
        const ImVec2 a(p.x + (availW - bw) * 0.5f, p.y + 20.0f);
        theme::sticker(cdl, a, ImVec2(a.x + bw, a.y + 150.0f), IM_COL32(255, 255, 255, 255), 24.0f, 6.0f, 3.0f);
        drawIcon(cdl, Icon::Palette, ImVec2(a.x + 70.0f, a.y + 75.0f), 64.0f, theme::U32(theme::Ink));
        theme::displayText(cdl, ImVec2(a.x + 130.0f, a.y + 36.0f), 26.0f, theme::U32(theme::Ink), "Nothing saved yet");
        cdl->AddText(ImGui::GetFont(), 17.0f, ImVec2(a.x + 130.0f, a.y + 76.0f), theme::U32(theme::InkSoft),
                     "Color or draw something, then press Save.", nullptr, bw - 150.0f);
        ImGui::Dummy(ImVec2(availW, 190.0f));
    }
    else {
        const float gap = 30.0f;
        const int cols = std::max(1, static_cast<int>((availW + gap) / (250.0f + gap)));
        const float cardW = (availW - gap * static_cast<float>(cols - 1)) / static_cast<float>(cols);
        const ImVec2 size(cardW, cardW * 0.98f);

        int shown = 0;
        int removeIdx = -1;
        for (int i = static_cast<int>(ctx.recentWorks.size()) - 1; i >= 0; --i, ++shown) {
            const WorkItem& w = ctx.recentWorks[i];
            if (shown % cols != 0) ImGui::SameLine(0, gap);
            else if (shown > 0) ImGui::Dummy(ImVec2(1, 8));

            TileOptions o;
            o.cover = true;
            o.angle = tileAngle(shown);
            o.pin = tilePin(shown);
            o.label = w.title.c_str();
            o.badge = w.modeLabel.c_str();
            o.showRemove = true;
            const std::string id = "work" + std::to_string(i);
            const int r = imageTile(id.c_str(), size, w.filePath, o);
            if (r == 1 && ctx.onOpenSavedWork) ctx.onOpenSavedWork(i, ctx.userData);
            if (r == 2) removeIdx = i;
        }
        if (removeIdx >= 0 && ctx.onRemoveWork) ctx.onRemoveWork(removeIdx, ctx.userData);
    }

    ImGui::Dummy(ImVec2(1, 50));
    ImGui::EndChild();
    ImGui::End();
    ImGui::PopStyleVar(2);
}

} // namespace ui
