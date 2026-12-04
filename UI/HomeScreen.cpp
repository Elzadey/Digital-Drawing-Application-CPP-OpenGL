#include "HomeScreen.h"
#include "AppTheme.h"
#include "Icons.h"
#include "ThumbCache.h"
#include <Imgui/imgui.h>
#include <algorithm>
#include <string>

namespace ui {

namespace {
    // Big clickable hero tile. Returns true when clicked.
    bool heroTile(const char* id, ImVec2 size, const char* title, const char* desc,
                  const ImVec4& bg, const ImVec4& accent, Icon icon, const char* btn) {
        ImVec2 p0 = ImGui::GetCursorScreenPos();
        const bool clicked = ImGui::InvisibleButton(id, size);
        const bool hov = ImGui::IsItemHovered();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float lift = hov ? -3.0f : 0.0f;
        p0.y += lift;
        const ImVec2 p1(p0.x + size.x, p0.y + size.y);

        dl->AddRectFilled(ImVec2(p0.x + 2, p0.y + 8), ImVec2(p1.x + 2, p1.y + 8),
                          IM_COL32(50, 40, 110, hov ? 46 : 24), 28.0f);
        dl->AddRectFilled(p0, p1, theme::U32(bg), 28.0f);
        dl->PushClipRect(p0, p1, true);
        dl->AddCircleFilled(ImVec2(p1.x - 40, p0.y + 30), 100.0f,
                            theme::U32(ImVec4(accent.x, accent.y, accent.z, 0.35f)));
        dl->AddCircleFilled(ImVec2(p1.x - 150, p1.y + 10), 64.0f, IM_COL32(255, 255, 255, 90));
        dl->PopClipRect();
        drawIcon(dl, icon, ImVec2(p1.x - 78, p0.y + size.y * 0.5f), 96.0f, IM_COL32(31, 20, 101, 215));

        theme::displayText(dl, ImVec2(p0.x + 28, p0.y + 24), 30.0f, theme::U32(theme::Ink), title);
        dl->AddText(ImGui::GetFont(), 17.0f, ImVec2(p0.x + 28, p0.y + 66), theme::U32(theme::InkSoft),
                    desc, nullptr, size.x - 190.0f);

        const ImVec2 b0(p0.x + 28, p1.y - 64);
        const ImVec2 b1(b0.x + 190, b0.y + 44);
        dl->AddRectFilled(b0, b1, theme::U32(hov ? theme::AccentHot : theme::Accent), 16.0f);
        const ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(18.0f, 10000.0f, 0.0f, btn);
        dl->AddText(ImGui::GetFont(), 18.0f, ImVec2(b0.x + (190 - ts.x) * 0.5f, b0.y + (44 - ts.y) * 0.5f),
                    IM_COL32_WHITE, btn);
        return clicked;
    }
}

void HomeScreen::render(AppState& app, int windowWidth, int windowHeight, HomeContext& ctx) {
    const float W = static_cast<float>(windowWidth);
    const float H = static_cast<float>(windowHeight);

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(W, H));
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::Begin("##HomeDashboard", nullptr, flags);

    const float sideW = 250.0f;
    renderSidebar(app, H);

    ImGui::SameLine(0, 0);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, theme::Cream);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::BeginChild("##HomeMain", ImVec2(W - sideW, H), false);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    ImGui::Dummy(ImVec2(1, 26));
    ImGui::Indent(32.0f);
    const float availW = ImGui::GetContentRegionAvail().x - 32.0f;
    const UserSession& s = app.session();

    // Header
    {
        const ImVec2 top = ImGui::GetCursorScreenPos();
        const std::string hello = "Hello, " + s.displayName + "!";
        theme::heading(hello.c_str(), 34.0f, theme::Ink);
        ImGui::TextColored(theme::InkSoft, "What would you like to create today?");
        drawAvatar(ImGui::GetWindowDrawList(), ImVec2(top.x + availW - 30.0f, top.y + 30.0f), 30.0f, s.avatar);
    }
    ImGui::Dummy(ImVec2(1, 14));

    switch (tab_) {
    case Dashboard:
        renderHero(ctx, availW);
        ImGui::Dummy(ImVec2(1, 18));
        renderProjects(ctx, availW, true);
        break;
    case MyProjects:
        renderProjects(ctx, availW, false);
        break;
    case Shared:
        theme::heading("Shared projects", 24.0f, theme::Ink);
        ImGui::TextColored(theme::InkSoft, "Rooms you were invited to will appear here (coming with Collaboration).");
        break;
    case Templates:
        theme::heading("Templates", 24.0f, theme::Ink);
        ImGui::TextColored(theme::InkSoft, "Ready-made canvases and coloring pages will appear here soon.");
        break;
    case Settings:
        theme::heading("Settings", 24.0f, theme::Ink);
        ImGui::TextColored(theme::InkSoft, "Playing as %s", s.displayName.c_str());
        ImGui::Dummy(ImVec2(1, 8));
        if (theme::secondaryButton("Switch player", ImVec2(180.0f, 46.0f))) {
            app.logout();
        }
        break;
    }

    ImGui::Dummy(ImVec2(1, 40));
    ImGui::EndChild();

    ImGui::End();
    ImGui::PopStyleVar(2);
}

void HomeScreen::renderSidebar(AppState& app, float height) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(1, 1, 1, 1));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::BeginChild("##HomeSidebar", ImVec2(250.0f, height), false, ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImGui::Dummy(ImVec2(1, 24));
    ImGui::Indent(18.0f);

    {
        const ImVec2 p = ImGui::GetCursorScreenPos();
        dl->AddRectFilled(p, ImVec2(p.x + 44, p.y + 44), theme::U32(theme::Accent), 14.0f);
        drawIcon(dl, Icon::Brush, ImVec2(p.x + 22, p.y + 22), 26.0f, IM_COL32_WHITE);
        theme::displayText(dl, ImVec2(p.x + 56, p.y + 8), 24.0f, theme::U32(theme::Ink), "Paint Studio");
        ImGui::Dummy(ImVec2(1, 44));
    }
    ImGui::Dummy(ImVec2(1, 22));

    struct Nav { const char* label; Icon icon; };
    static const Nav items[5] = {
        { "Home", Icon::Home }, { "My projects", Icon::Layers }, { "Shared", Icon::Symmetry },
        { "Templates", Icon::Palette }, { "Settings", Icon::Sliders }
    };
    const float itemW = 250.0f - 36.0f;
    for (int i = 0; i < 5; ++i) {
        ImGui::PushID(i);
        const ImVec2 q = ImGui::GetCursorScreenPos();
        const bool clicked = ImGui::InvisibleButton("##nav", ImVec2(itemW, 46.0f));
        const bool hov = ImGui::IsItemHovered();
        const bool active = (tab_ == i);
        if (active || hov) {
            dl->AddRectFilled(q, ImVec2(q.x + itemW, q.y + 46.0f),
                              active ? theme::U32(theme::Accent) : IM_COL32(236, 233, 250, 255), 14.0f);
        }
        const ImU32 fg = active ? IM_COL32_WHITE : theme::U32(theme::Ink);
        drawIcon(dl, items[i].icon, ImVec2(q.x + 26.0f, q.y + 23.0f), 24.0f, fg);
        const float fs = ImGui::GetFontSize();
        dl->AddText(ImGui::GetFont(), fs, ImVec2(q.x + 54.0f, q.y + (46.0f - fs) * 0.5f), fg, items[i].label);
        if (clicked) tab_ = i;
        ImGui::PopID();
    }

    // Player badge at the bottom
    ImGui::SetCursorPosY(height - 84.0f);
    {
        const ImVec2 f = ImGui::GetCursorScreenPos();
        const UserSession& s = app.session();
        drawAvatar(dl, ImVec2(f.x + 26.0f, f.y + 26.0f), 24.0f, s.avatar);
        dl->AddText(ImGui::GetFont(), 17.0f, ImVec2(f.x + 62.0f, f.y + 6.0f), theme::U32(theme::Ink), s.displayName.c_str());
        dl->AddText(ImGui::GetFont(), 14.0f, ImVec2(f.x + 62.0f, f.y + 29.0f), theme::U32(theme::InkSoft), "Player");
        ImGui::Dummy(ImVec2(itemW, 56.0f));
    }

    ImGui::EndChild();
}

void HomeScreen::renderHero(HomeContext& ctx, float availW) {
    const float gap = 20.0f;
    float tileW = (availW - gap) * 0.5f;
    const bool stacked = tileW < 330.0f;
    if (stacked) tileW = availW;
    const ImVec2 size(tileW, 190.0f);

    if (heroTile("##heroColor", size, "Color Together",
                 "Pick a ready-made drawing and color it - alone or with friends.",
                 theme::Pink, ImVec4(1.0f, 0.55f, 0.70f, 1.0f), Icon::Palette, "Start coloring")) {
        if (ctx.onColorTogether) ctx.onColorTogether(ctx.userData);
    }
    if (!stacked) ImGui::SameLine(0, gap);
    if (heroTile("##heroDraw", size, "Draw Together",
                 "Open a free canvas, invite friends and draw on a shared board.",
                 theme::Blue, ImVec4(0.45f, 0.65f, 1.0f, 1.0f), Icon::Pencil, "Start drawing")) {
        if (ctx.onDrawTogether) ctx.onDrawTogether(ctx.userData);
    }
}

void HomeScreen::renderProjects(HomeContext& ctx, float availW, bool dashboard) {
    const ImVec2 start = ImGui::GetCursorScreenPos();
    theme::heading(dashboard ? "Recent projects" : "My projects", 24.0f, theme::Ink);
    const ImVec2 after = ImGui::GetCursorScreenPos();

    if (dashboard) {
        ImGui::SetCursorScreenPos(ImVec2(start.x + availW - 170.0f, start.y));
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 b0 = ImGui::GetCursorScreenPos();
        const bool clicked = ImGui::InvisibleButton("##newProject", ImVec2(170.0f, 40.0f));
        const bool hov = ImGui::IsItemHovered();
        dl->AddRectFilled(b0, ImVec2(b0.x + 170.0f, b0.y + 40.0f), theme::U32(hov ? theme::AccentHot : theme::Accent), 14.0f);
        const ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(17.0f, 10000.0f, 0.0f, "+ New project");
        dl->AddText(ImGui::GetFont(), 17.0f, ImVec2(b0.x + (170.0f - ts.x) * 0.5f, b0.y + (40.0f - ts.y) * 0.5f),
                    IM_COL32_WHITE, "+ New project");
        if (clicked && ctx.onNewProject) ctx.onNewProject(ctx.userData);
        ImGui::SetCursorScreenPos(after);
    }

    if (ctx.recentWorks.empty()) {
        ImGui::TextColored(theme::InkSoft, "No projects yet. Start coloring or drawing, then press Save.");
        return;
    }

    const float gap = 20.0f;
    const int cols = std::max(1, static_cast<int>((availW + gap) / (250.0f + gap)));
    const float tileW = (availW - gap * static_cast<float>(cols - 1)) / static_cast<float>(cols);
    const ImVec2 size(tileW, tileW * 0.68f);
    const int limit = dashboard ? 8 : 100000;

    int shown = 0;
    int removeIdx = -1;
    for (int i = static_cast<int>(ctx.recentWorks.size()) - 1; i >= 0 && shown < limit; --i, ++shown) {
        const WorkItem& w = ctx.recentWorks[i];
        if (shown % cols != 0) ImGui::SameLine(0, gap);

        TileOptions o;
        o.cover = true;
        o.label = w.title.c_str();
        o.sublabel = w.modeLabel.c_str();
        o.showRemove = true;
        const std::string id = "work" + std::to_string(i);
        const int r = imageTile(id.c_str(), size, w.filePath, o);
        if (r == 1 && ctx.onOpenSavedWork) ctx.onOpenSavedWork(i, ctx.userData);
        if (r == 2) removeIdx = i;
    }
    if (removeIdx >= 0 && ctx.onRemoveWork) ctx.onRemoveWork(removeIdx, ctx.userData);
}

} // namespace ui
