#include "SplashScreen.h"
#include "AppTheme.h"
#include <Imgui/imgui.h>
#include <algorithm>
#include <cmath>
#include <cfloat>

namespace ui {

namespace {
    void drawCentered(ImDrawList* dl, float cx, float y, float size, ImU32 col, const char* text) {
        ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
        dl->AddText(ImGui::GetFont(), size, ImVec2(cx - ts.x * 0.5f, y), col, text);
    }
}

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
    const float t = app.screenTime();
    const float fade = std::min(t / 0.6f, 1.0f);           // fade-in
    const float progress = std::min(t / kLoadSeconds, 1.0f);
    const bool ready = progress >= 1.0f;

    // Background gradient (pastel pink -> blue).
    dl->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(W, H),
        ImGui::GetColorU32(ImVec4(1.00f, 0.90f, 0.94f, 1)),
        ImGui::GetColorU32(ImVec4(0.88f, 0.92f, 1.00f, 1)),
        ImGui::GetColorU32(ImVec4(0.84f, 0.96f, 0.92f, 1)),
        ImGui::GetColorU32(ImVec4(0.96f, 0.90f, 1.00f, 1)));

    const float cx = W * 0.5f;
    const float cy = H * 0.5f - 60.0f;
    const float bob = std::sin(t * 2.2f) * 5.0f;

    auto a = [&](ImVec4 c) { c.w *= fade; return ImGui::GetColorU32(c); };

    // Logo: rounded tile + brush stroke + palette dots.
    ImVec2 p0(cx - 62, cy - 62 + bob), p1(cx + 62, cy + 62 + bob);
    dl->AddRectFilled(ImVec2(p0.x + 4, p0.y + 8), ImVec2(p1.x + 4, p1.y + 8), a(ImVec4(0, 0, 0, 0.10f)), 30.0f);
    dl->AddRectFilled(p0, p1, a(theme::Accent), 30.0f);
    dl->AddBezierCubic(ImVec2(cx - 36, cy + 22 + bob), ImVec2(cx - 20, cy - 40 + bob),
                       ImVec2(cx + 10, cy + 40 + bob), ImVec2(cx + 36, cy - 22 + bob),
                       a(ImVec4(1, 1, 1, 1)), 9.0f);
    const ImVec4 dots[3] = { ImVec4(1.0f, 0.55f, 0.65f, 1), ImVec4(1.0f, 0.85f, 0.35f, 1), ImVec4(0.45f, 0.90f, 0.70f, 1) };
    for (int i = 0; i < 3; ++i) {
        dl->AddCircleFilled(ImVec2(cx - 26 + i * 26, cy + 42 + bob), 7.0f, a(dots[i]));
    }

    drawCentered(dl, cx, cy + 86.0f, 38.0f, a(theme::Ink), "Paint Studio");
    drawCentered(dl, cx, cy + 132.0f, 18.0f, a(theme::InkSoft), "Draw. Color. Create - together.");

    // Loading bar / Get Started button area.
    const float barW = 260.0f, barH = 8.0f;
    const float barY = cy + 190.0f;
    if (!ready) {
        dl->AddRectFilled(ImVec2(cx - barW * 0.5f, barY), ImVec2(cx + barW * 0.5f, barY + barH),
                          a(ImVec4(1, 1, 1, 0.7f)), 6.0f);
        dl->AddRectFilled(ImVec2(cx - barW * 0.5f, barY),
                          ImVec2(cx - barW * 0.5f + barW * progress, barY + barH),
                          a(theme::Accent), 6.0f);
        drawCentered(dl, cx, barY + 16.0f, 15.0f, a(theme::InkSoft), "Loading...");
    }
    else {
        ImGui::SetCursorScreenPos(ImVec2(cx - 110.0f, barY - 14.0f));
        if (theme::primaryButton("Get Started", ImVec2(220.0f, 46.0f))) {
            app.navigate(app.session().loggedIn ? Screen::Home : Screen::Login);
        }
    }

    ImGui::End();
    ImGui::PopStyleVar(2);
}

} // namespace ui
