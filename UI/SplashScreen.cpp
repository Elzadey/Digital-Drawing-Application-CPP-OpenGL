#include "SplashScreen.h"
#include "AppTheme.h"
#include "Icons.h"
#include <Imgui/imgui.h>
#include <algorithm>
#include <cmath>

namespace ui {

void SplashScreen::render(AppState& app, int windowWidth, int windowHeight) const {
    const float W = static_cast<float>(windowWidth);
    const float H = static_cast<float>(windowHeight);

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(W, H));
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::Begin("##Splash", nullptr, flags);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    theme::doodleBackground(dl, ImVec2(0, 0), ImVec2(W, H));

    const float t = app.screenTime();
    const float progress = std::min(t / kLoadSeconds, 1.0f);
    const bool ready = progress >= 1.0f;
    const ImU32 ink = theme::U32(theme::Ink);

    const float cx = W * 0.5f;
    const float cy = H * 0.5f - 90.0f;
    const float bob = std::sin(t * 2.4f) * 6.0f;

    // Logo disc
    const ImVec2 c(cx, cy + bob);
    dl->AddCircleFilled(ImVec2(c.x, c.y + 7.0f), 86.0f, ink);
    dl->AddCircleFilled(c, 86.0f, theme::U32(theme::Yellow));
    dl->AddCircle(c, 86.0f, ink, 0, 4.0f);
    drawIcon(dl, Icon::Brush, c, 104.0f, ink);

    // Title
    const char* title = "Paint Studio";
    const ImVec2 ts = theme::displaySize(62.0f, title);
    theme::outlinedText(dl, ImVec2(cx - ts.x * 0.5f, cy + 108.0f), 62.0f, IM_COL32(255, 255, 255, 255), title, 3.5f);

    // Tagline pill
    const char* tag = "Draw. Color. Create together.";
    const ImVec2 gs = theme::displaySize(22.0f, tag);
    const ImVec2 a(cx - gs.x * 0.5f - 22.0f, cy + 196.0f);
    const ImVec2 b(cx + gs.x * 0.5f + 22.0f, a.y + 46.0f);
    theme::sticker(dl, a, b, IM_COL32(255, 255, 255, 255), 16.0f, 4.0f, 3.0f);
    theme::displayText(dl, ImVec2(a.x + 22.0f, a.y + (46.0f - gs.y) * 0.5f), 22.0f, ink, tag);

    // Loading bar / start button
    const float by = cy + 290.0f;
    if (!ready) {
        const float bw = 260.0f, bh = 18.0f;
        const ImVec2 b0(cx - bw * 0.5f, by), b1(cx + bw * 0.5f, by + bh);
        theme::sticker(dl, b0, b1, IM_COL32(255, 255, 255, 255), 9.0f, 3.0f, 3.0f);
        const float fw = std::max(bh, bw * progress);
        dl->AddRectFilled(ImVec2(b0.x + 2.0f, b0.y + 2.0f), ImVec2(b0.x + fw - 2.0f, b1.y - 2.0f),
                          theme::U32(theme::Yellow), 7.0f);
        dl->AddRect(b0, b1, ink, 9.0f, 0, 3.0f);
    }
    else {
        ImGui::SetCursorScreenPos(ImVec2(cx - 140.0f, by - 12.0f));
        if (theme::stickerButton("##getStarted", ImVec2(280.0f, 68.0f), "Get Started", theme::U32(theme::Yellow), 28.0f)) {
            app.navigate(Screen::Login);
        }
    }

    ImGui::End();
    ImGui::PopStyleVar(2);
}

} // namespace ui
