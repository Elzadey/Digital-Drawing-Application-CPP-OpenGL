#include "LoginScreen.h"
#include "AppTheme.h"
#include "Icons.h"
#include <Imgui/imgui.h>
#include <algorithm>
#include <cctype>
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
    if (!loaded_) loadProfile();

    const float W = static_cast<float>(windowWidth);
    const float H = static_cast<float>(windowHeight);
    const ImU32 ink = theme::U32(theme::Ink);
    const ImU32 white = IM_COL32(255, 255, 255, 255);
    const ImU32 yellow = theme::U32(theme::Yellow);

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(W, H));
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::Begin("##Login", nullptr, flags);

    ImDrawList* bg = ImGui::GetWindowDrawList();
    theme::doodleBackground(bg, ImVec2(0, 0), ImVec2(W, H));

    // ---- site header ------------------------------------------------------
    const float hdrH = 64.0f;
    bg->AddRectFilled(ImVec2(0, 0), ImVec2(W, hdrH), white);
    bg->AddLine(ImVec2(0, hdrH - 1.5f), ImVec2(W, hdrH - 1.5f), ink, 3.0f);
    bg->AddCircleFilled(ImVec2(44, 32), 21.0f, yellow);
    bg->AddCircle(ImVec2(44, 32), 21.0f, ink, 0, 3.0f);
    drawIcon(bg, Icon::Brush, ImVec2(44, 32), 24.0f, ink);
    theme::displayText(bg, ImVec2(76, 15), 32.0f, ink, "Paint Studio");
    ImGui::SetCursorScreenPos(ImVec2(W - 200.0f, 9.0f));
    if (theme::stickerButton("##myPictures", ImVec2(170.0f, 42.0f), "My pictures", white, 19.0f)) {
        app.navigate(Screen::Home);
    }

    // ---- scrolling body ---------------------------------------------------
    ImGui::SetCursorScreenPos(ImVec2(0, hdrH));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::BeginChild("##playBody", ImVec2(W, H - hdrH), false);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float cw = std::min(880.0f, W - 32.0f);
    const float cardX = (W - cw) * 0.5f;
    const float cardY = origin.y + 26.0f;
    const float cardH = 590.0f + (joinOpen_ ? 128.0f : 0.0f);
    const float padX = 30.0f;
    const float innerW = cw - padX * 2.0f;
    const float colL = cardX + padX;

    theme::sticker(dl, ImVec2(cardX, cardY), ImVec2(cardX + cw, cardY + cardH), white, 24.0f, 7.0f, 3.0f);

    float y = cardY + 22.0f;

    // title
    {
        const char* title = "Let's color & draw together!";
        const ImVec2 ts = theme::displaySize(36.0f, title);
        theme::displayText(dl, ImVec2(cardX + (cw - ts.x) * 0.5f, y), 36.0f, ink, title);
    }
    y += 64.0f;

    // left column: big avatar + nickname
    bool enter = false;
    {
        const ImVec2 ctr(colL + 125.0f, y + 58.0f);
        dl->AddCircleFilled(ctr, 59.0f, ink);
        dl->AddCircleFilled(ctr, 55.0f, IM_COL32(255, 255, 255, 255));
        drawAvatar(dl, ctr, 52.0f, avatar_);
        theme::displayText(dl, ImVec2(colL, y + 124.0f), 18.0f, ink, "Your nickname");
        ImGui::SetCursorScreenPos(ImVec2(colL, y + 150.0f));
        ImGui::SetNextItemWidth(250.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(14.0f, 11.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 3.0f);
        enter = ImGui::InputTextWithHint("##nickname", "Type a name", nick_, sizeof(nick_),
                                         ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::PopStyleVar(2);
    }

    // right column: animal strip
    {
        const float rx = colL + 250.0f + 30.0f;
        const float availW = cardX + cw - padX - rx;
        const float gap = 6.0f;
        const float cell = std::min(56.0f, (availW - 9.0f * gap) / 10.0f);
        theme::displayText(dl, ImVec2(rx, y + 6.0f), 18.0f, ink, "Pick your animal");
        for (int i = 0; i < kAnimalCount; ++i) {
            ImGui::SetCursorScreenPos(ImVec2(rx + static_cast<float>(i) * (cell + gap), y + 38.0f));
            ImGui::PushID(i);
            const ImVec2 p = ImGui::GetCursorScreenPos();
            if (ImGui::InvisibleButton("##animal", ImVec2(cell, cell))) avatar_ = i;
            const bool hov = ImGui::IsItemHovered();
            const ImVec2 ctr(p.x + cell * 0.5f, p.y + cell * 0.5f - (hov ? 2.0f : 0.0f));
            if (i == avatar_) {
                dl->AddCircleFilled(ImVec2(ctr.x, ctr.y + 3.0f), cell * 0.5f + 2.0f, ink);
                dl->AddCircle(ctr, cell * 0.5f + 2.0f, ink, 0, 3.0f);
            }
            drawAvatar(dl, ctr, cell * 0.46f, i);
            if (hov) ImGui::SetTooltip("%s", animalName(i));
            ImGui::PopID();
        }
        const std::string who = std::string("You are a ") + animalName(avatar_) + "!";
        theme::displayText(dl, ImVec2(rx, y + 38.0f + cell + 22.0f), 30.0f, theme::U32(theme::Violet), who.c_str());
        theme::displayText(dl, ImVec2(rx, y + 38.0f + cell + 62.0f), 16.0f, theme::U32(theme::InkSoft),
                           "Your buddy shows next to your pictures.");
    }
    y += 212.0f;

    // mode buttons
    {
        static const Icon icons[4] = { Icon::Palette, Icon::Bucket, Icon::Pencil, Icon::Flower };
        const float gap = 12.0f;
        const float mw = (innerW - gap * 3.0f) / 4.0f;
        const float mh = 104.0f;
        for (int i = 0; i < 4; ++i) {
            ImGui::SetCursorScreenPos(ImVec2(colL + static_cast<float>(i) * (mw + gap), y));
            ImGui::PushID(100 + i);
            const ImVec2 p = ImGui::GetCursorScreenPos();
            if (ImGui::InvisibleButton("##mode", ImVec2(mw, mh))) mode_ = i;
            const bool hov = ImGui::IsItemHovered();
            const float dy = hov ? -2.0f : 0.0f;
            const ImVec2 a(p.x, p.y + dy), b(p.x + mw, p.y + mh + dy);
            theme::sticker(dl, a, b, (mode_ == i) ? yellow : white, 18.0f, 4.0f, 3.0f);
            drawIcon(dl, icons[i], ImVec2((a.x + b.x) * 0.5f, a.y + 40.0f), 46.0f, ink);
            const char* label = playModeName(i);
            const ImVec2 ts = theme::displaySize(18.0f, label);
            theme::displayText(dl, ImVec2(a.x + (mw - ts.x) * 0.5f, b.y - ts.y - 12.0f), 18.0f, ink, label);
            ImGui::PopID();
        }
    }
    y += 104.0f + 28.0f;

    // round timer
    {
        static const int values[4] = { 0, 8, 15, 20 };
        static const char* names[4] = { "Off", "8 min", "15 min", "20 min" };
        const char* lab = "Round timer";
        const ImVec2 ls = theme::displaySize(18.0f, lab);
        float widths[4];
        float total = ls.x + 16.0f;
        for (int i = 0; i < 4; ++i) {
            widths[i] = theme::displaySize(16.0f, names[i]).x + 30.0f;
            total += widths[i] + 8.0f;
        }
        float x = cardX + (cw - total) * 0.5f;
        theme::displayText(dl, ImVec2(x, y + 6.0f), 18.0f, ink, lab);
        x += ls.x + 16.0f;
        for (int i = 0; i < 4; ++i) {
            ImGui::SetCursorScreenPos(ImVec2(x, y));
            ImGui::PushID(200 + i);
            if (ImGui::InvisibleButton("##timer", ImVec2(widths[i], 34.0f))) timer_ = values[i];
            const bool on = (timer_ == values[i]);
            theme::sticker(dl, ImVec2(x, y), ImVec2(x + widths[i], y + 34.0f), on ? yellow : white, 17.0f, 0.0f, 2.0f);
            const ImVec2 ts = theme::displaySize(16.0f, names[i]);
            theme::displayText(dl, ImVec2(x + (widths[i] - ts.x) * 0.5f, y + (34.0f - ts.y) * 0.5f), 16.0f, ink, names[i]);
            ImGui::PopID();
            x += widths[i] + 8.0f;
        }
    }
    y += 34.0f + 22.0f;

    // Play + Join
    bool play = enter;
    {
        const float gap = 12.0f;
        const float bw = (innerW - gap) * 0.5f;
        ImGui::SetCursorScreenPos(ImVec2(colL, y));
        if (theme::stickerButton("##play", ImVec2(bw, 68.0f), "Play", yellow, 32.0f)) play = true;
        ImGui::SetCursorScreenPos(ImVec2(colL + bw + gap, y));
        if (theme::stickerButton("##join", ImVec2(bw, 68.0f), "Join with a code", joinOpen_ ? theme::U32(theme::Cream) : white, 24.0f)) {
            joinOpen_ = !joinOpen_;
            joinMsg_.clear();
        }
    }
    y += 68.0f + 22.0f;

    if (joinOpen_) {
        theme::displayText(dl, ImVec2(colL, y), 19.0f, ink, "Enter the room code");
        ImGui::SetCursorScreenPos(ImVec2(colL, y + 30.0f));
        ImGui::SetNextItemWidth(250.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(14.0f, 11.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 3.0f);
        ImGui::InputTextWithHint("##code", "K7P-2MX", code_, sizeof(code_), ImGuiInputTextFlags_CharsUppercase);
        ImGui::PopStyleVar(2);
        ImGui::SetCursorScreenPos(ImVec2(colL + 270.0f, y + 26.0f));
        if (theme::stickerButton("##joinRoom", ImVec2(190.0f, 50.0f), "Join the room", theme::U32(theme::Teal), 20.0f)) {
            joinMsg_ = "Online rooms are coming soon. For now pick a mode and press Play.";
        }
        if (!joinMsg_.empty()) {
            theme::displayText(dl, ImVec2(colL, y + 86.0f), 16.0f, theme::U32(theme::Coral), joinMsg_.c_str());
        }
        y += 128.0f;
    }

    // footer line
    {
        const char* txt = "Free   -   No account   -   Saved on this computer";
        const ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(16.0f, 10000.0f, 0.0f, txt);
        dl->AddText(ImGui::GetFont(), 16.0f, ImVec2(cardX + (cw - ts.x) * 0.5f, y), theme::U32(theme::InkSoft), txt);
    }

    // word tags under the card
    {
        static const char* words[4] = { "Draw", "color", "share", "together" };
        theme::wordTags(dl, ImVec2(W * 0.5f, cardY + cardH + 34.0f), words, 4, 34.0f);
    }

    // make the scroll area cover everything we drew
    ImGui::SetCursorScreenPos(ImVec2(cardX, cardY));
    ImGui::Dummy(ImVec2(cw, cardH + 140.0f));

    ImGui::EndChild();
    ImGui::End();
    ImGui::PopStyleVar(2);

    if (play) {
        UserSession& s = app.session();
        s.loggedIn = true;
        s.isGuest = false;
        s.displayName = nick_[0] ? std::string(nick_) : std::string("Artist");
        s.avatar = avatar_;
        app.playMode = mode_;
        app.timerMinutes = timer_;
        saveProfile();
        if (ctx.onPlay) ctx.onPlay(mode_, ctx.userData);
    }
}

} // namespace ui
