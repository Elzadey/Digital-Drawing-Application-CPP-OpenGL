#include "LoginScreen.h"
#include "AppTheme.h"
#include "Icons.h"
#include <Imgui/imgui.h>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <string>

namespace ui {

void LoginScreen::loadProfile() {
    loaded_ = true;
    std::ifstream in("profile.txt");
    if (!in) return;
    std::string name;
    std::getline(in, name);
    int av = 0;
    in >> av;
    std::strncpy(nick_, name.c_str(), sizeof(nick_) - 1);
    nick_[sizeof(nick_) - 1] = '\0';
    avatar_ = ((av % kAnimalCount) + kAnimalCount) % kAnimalCount;
}

void LoginScreen::saveProfile() const {
    std::ofstream out("profile.txt", std::ios::trunc);
    if (!out) return;
    out << nick_ << "\n" << avatar_ << "\n";
}

void LoginScreen::render(AppState& app, int windowWidth, int windowHeight, LoginContext& ctx) {
    (void)ctx;
    if (!loaded_) loadProfile();

    const float W = static_cast<float>(windowWidth);
    const float H = static_cast<float>(windowHeight);

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(W, H));
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::Begin("##Login", nullptr, flags);

    ImDrawList* bg = ImGui::GetWindowDrawList();
    bg->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(W, H),
        ImGui::GetColorU32(ImVec4(1.00f, 0.90f, 0.94f, 1)),
        ImGui::GetColorU32(ImVec4(0.88f, 0.92f, 1.00f, 1)),
        ImGui::GetColorU32(ImVec4(0.84f, 0.96f, 0.92f, 1)),
        ImGui::GetColorU32(ImVec4(0.96f, 0.90f, 1.00f, 1)));

    const float cardW = 520.0f;
    const float cardH = std::min(680.0f, H - 24.0f);
    ImGui::SetCursorPos(ImVec2((W - cardW) * 0.5f, (H - cardH) * 0.5f));

    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 30.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(36.0f, 28.0f));
    ImGui::BeginChild("##loginCard", ImVec2(cardW, cardH), true);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float innerW = ImGui::GetContentRegionAvail().x;

    // Title
    {
        const char* title = "Welcome to Paint Studio";
        const ImVec2 ts = theme::displaySize(30.0f, title);
        ImVec2 p = ImGui::GetCursorScreenPos();
        theme::displayText(dl, ImVec2(p.x + (innerW - ts.x) * 0.5f, p.y), 30.0f, theme::U32(theme::Ink), title);
        ImGui::Dummy(ImVec2(innerW, ts.y + 4.0f));
        theme::centeredText("Pick a nickname and an animal buddy - no account needed", theme::InkSoft);
    }
    ImGui::Dummy(ImVec2(1, 6));

    // Big avatar preview
    {
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImVec2 ctr(p.x + innerW * 0.5f, p.y + 62.0f);
        dl->AddCircleFilled(ctr, 62.0f, IM_COL32(255, 255, 255, 255));
        dl->AddCircle(ctr, 62.0f, theme::U32(theme::Ink), 0, 4.0f);
        drawAvatar(dl, ctr, 56.0f, avatar_);
        ImGui::Dummy(ImVec2(innerW, 128.0f));
    }

    // Nickname
    ImGui::TextColored(theme::Ink, "Your nickname");
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(14.0f, 12.0f));
    const bool enter = ImGui::InputTextWithHint("##nickname", "Type a name (max 14 letters)",
                                                nick_, sizeof(nick_), ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::PopStyleVar();

    ImGui::Dummy(ImVec2(1, 4));
    ImGui::TextColored(theme::Ink, "Pick your animal");

    // Animal grid: 5 x 2
    {
        const float cell = 64.0f, gap = 10.0f;
        const float gridW = 5.0f * cell + 4.0f * gap;
        const float startX = ImGui::GetCursorPosX() + (innerW - gridW) * 0.5f;
        for (int row = 0; row < 2; ++row) {
            ImGui::SetCursorPosX(startX);
            for (int col = 0; col < 5; ++col) {
                const int idx = row * 5 + col;
                if (col > 0) ImGui::SameLine(0.0f, gap);
                ImGui::PushID(idx);
                ImVec2 p = ImGui::GetCursorScreenPos();
                if (ImGui::InvisibleButton("##animal", ImVec2(cell, cell))) avatar_ = idx;
                const bool hov = ImGui::IsItemHovered();
                const ImVec2 ctr(p.x + cell * 0.5f, p.y + cell * 0.5f);
                if (idx == avatar_) {
                    dl->AddCircleFilled(ctr, cell * 0.5f, theme::U32(theme::Accent));
                }
                else if (hov) {
                    dl->AddCircleFilled(ctr, cell * 0.5f, IM_COL32(222, 218, 248, 255));
                }
                drawAvatar(dl, ctr, cell * 0.4f, idx);
                if (hov) ImGui::SetTooltip("%s", animalName(idx));
                ImGui::PopID();
            }
        }
    }

    ImGui::Dummy(ImVec2(1, 8));
    const bool go = theme::primaryButton("Let's play", ImVec2(-1.0f, 56.0f));
    if (go || enter) {
        UserSession& s = app.session();
        s.loggedIn = true;
        s.isGuest = false;
        s.displayName = nick_[0] ? std::string(nick_) : std::string("Artist");
        s.avatar = avatar_;
        saveProfile();
        app.navigate(Screen::Home);
    }
    ImGui::Dummy(ImVec2(1, 2));
    theme::centeredText("Free  -  No account  -  Your work stays on this computer", theme::InkSoft);

    ImGui::EndChild();
    ImGui::PopStyleVar(2);

    ImGui::End();
    ImGui::PopStyleVar(2);
}

} // namespace ui
