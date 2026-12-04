#include "AppTheme.h"
#include <cstdio>
#include <cfloat>

namespace ui {
namespace theme {

static ImFont* g_display = nullptr;

static bool fileExists(const char* path) {
    FILE* f = std::fopen(path, "rb");
    if (!f) return false;
    std::fclose(f);
    return true;
}

void loadFonts(float px) {
    ImGuiIO& io = ImGui::GetIO();
    const char* regular[] = {
        "C:\\Windows\\Fonts\\segoeui.ttf",
        "C:\\Windows\\Fonts\\arial.ttf",
        "C:\\Windows\\Fonts\\tahoma.ttf"
    };
    const char* bold[] = {
        "C:\\Windows\\Fonts\\segoeuib.ttf",
        "C:\\Windows\\Fonts\\arialbd.ttf",
        "C:\\Windows\\Fonts\\tahomabd.ttf"
    };
    for (const char* p : regular) {
        if (!fileExists(p)) continue;
        ImFont* f = io.Fonts->AddFontFromFileTTF(p, px);
        if (f) { io.FontDefault = f; break; }
    }
    for (const char* p : bold) {
        if (!fileExists(p)) continue;
        g_display = io.Fonts->AddFontFromFileTTF(p, 44.0f);
        if (g_display) break;
    }
}

ImFont* displayFont() {
    return g_display ? g_display : ImGui::GetFont();
}

ImVec2 displaySize(float size, const char* text) {
    return displayFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
}

void displayText(ImDrawList* dl, ImVec2 pos, float size, ImU32 col, const char* text) {
    dl->AddText(displayFont(), size, pos, col, text);
}

void heading(const char* text, float size, const ImVec4& col) {
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImVec2 s = displaySize(size, text);
    ImGui::Dummy(ImVec2(s.x, s.y + 6.0f));
    ImGui::GetWindowDrawList()->AddText(displayFont(), size, p, U32(col), text);
}

void apply() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 12.0f;
    s.ChildRounding = 16.0f;
    s.FrameRounding = 12.0f;
    s.PopupRounding = 12.0f;
    s.GrabRounding = 10.0f;
    s.ScrollbarRounding = 10.0f;
    s.TabRounding = 10.0f;
    s.WindowPadding = ImVec2(14.0f, 14.0f);
    s.FramePadding = ImVec2(12.0f, 8.0f);
    s.ItemSpacing = ImVec2(10.0f, 10.0f);
    s.ScrollbarSize = 12.0f;
    s.FrameBorderSize = 0.0f;
    s.WindowBorderSize = 0.0f;
    s.ChildBorderSize = 1.0f;

    ImVec4* c = s.Colors;
    c[ImGuiCol_Text]           = Ink;
    c[ImGuiCol_TextDisabled]   = InkSoft;
    c[ImGuiCol_WindowBg]       = Cream;
    c[ImGuiCol_ChildBg]        = ImVec4(1, 1, 1, 1);
    c[ImGuiCol_PopupBg]        = ImVec4(1, 1, 1, 1);
    c[ImGuiCol_Border]         = ImVec4(0.88f, 0.87f, 0.92f, 1.0f);
    c[ImGuiCol_FrameBg]        = ImVec4(0.94f, 0.93f, 0.97f, 1.0f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.90f, 0.89f, 0.97f, 1.0f);
    c[ImGuiCol_FrameBgActive]  = ImVec4(0.86f, 0.84f, 0.97f, 1.0f);
    c[ImGuiCol_Button]         = ImVec4(0.90f, 0.89f, 0.97f, 1.0f);
    c[ImGuiCol_ButtonHovered]  = ImVec4(0.84f, 0.82f, 0.96f, 1.0f);
    c[ImGuiCol_ButtonActive]   = ImVec4(0.78f, 0.75f, 0.95f, 1.0f);
    c[ImGuiCol_Header]         = ImVec4(0.88f, 0.86f, 0.97f, 1.0f);
    c[ImGuiCol_HeaderHovered]  = ImVec4(0.82f, 0.80f, 0.96f, 1.0f);
    c[ImGuiCol_HeaderActive]   = ImVec4(0.76f, 0.73f, 0.95f, 1.0f);
    c[ImGuiCol_CheckMark]      = Accent;
    c[ImGuiCol_SliderGrab]     = Accent;
    c[ImGuiCol_SliderGrabActive] = AccentHot;
    c[ImGuiCol_TitleBg]        = ImVec4(0.92f, 0.91f, 0.97f, 1.0f);
    c[ImGuiCol_TitleBgActive]  = ImVec4(0.86f, 0.84f, 0.97f, 1.0f);
    c[ImGuiCol_TitleBgCollapsed] = ImVec4(0.92f, 0.91f, 0.97f, 1.0f);
    c[ImGuiCol_Separator]      = ImVec4(0.88f, 0.87f, 0.92f, 1.0f);
    c[ImGuiCol_ScrollbarBg]    = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab]  = ImVec4(0.80f, 0.77f, 0.95f, 1.0f);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.72f, 0.68f, 0.93f, 1.0f);
    c[ImGuiCol_ScrollbarGrabActive]  = ImVec4(0.62f, 0.57f, 0.90f, 1.0f);
}

bool primaryButton(const char* label, ImVec2 size) {
    ImGui::PushStyleColor(ImGuiCol_Button, Accent);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, AccentHot);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.34f, 0.28f, 0.82f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 1, 1));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 14.0f);
    bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(4);
    return clicked;
}

bool secondaryButton(const char* label, ImVec2 size) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1, 1, 1, 1));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.95f, 0.94f, 0.99f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.90f, 0.89f, 0.97f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.80f, 0.78f, 0.92f, 1.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 14.0f);
    bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(4);
    return clicked;
}

void centeredText(const char* text, const ImVec4& color) {
    float w = ImGui::CalcTextSize(text).x;
    float avail = ImGui::GetContentRegionAvail().x;
    if (avail > w) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail - w) * 0.5f);
    ImGui::TextColored(color, "%s", text);
}

} // namespace theme
} // namespace ui
