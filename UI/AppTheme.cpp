#include "AppTheme.h"
#include "Icons.h"
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <algorithm>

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
        "fonts\\Nunito.ttf",
        "C:\\Windows\\Fonts\\segoeui.ttf",
        "C:\\Windows\\Fonts\\arial.ttf",
        "C:\\Windows\\Fonts\\tahoma.ttf"
    };
    const char* bold[] = {
        "fonts\\Fredoka.ttf",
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
    s.ChildRounding = 18.0f;
    s.FrameRounding = 12.0f;
    s.PopupRounding = 14.0f;
    s.GrabRounding = 10.0f;
    s.ScrollbarRounding = 10.0f;
    s.TabRounding = 10.0f;
    s.WindowPadding = ImVec2(14.0f, 14.0f);
    s.FramePadding = ImVec2(12.0f, 8.0f);
    s.ItemSpacing = ImVec2(10.0f, 10.0f);
    s.ScrollbarSize = 12.0f;
    s.FrameBorderSize = 2.0f;
    s.PopupBorderSize = 2.0f;
    s.WindowBorderSize = 0.0f;
    s.ChildBorderSize = 3.0f;

    ImVec4* c = s.Colors;
    c[ImGuiCol_Text]           = Ink;
    c[ImGuiCol_TextDisabled]   = InkSoft;
    c[ImGuiCol_WindowBg]       = Pale;
    c[ImGuiCol_ChildBg]        = White;
    c[ImGuiCol_PopupBg]        = White;
    c[ImGuiCol_Border]         = Ink;
    c[ImGuiCol_FrameBg]        = Pale;
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.82f, 0.92f, 1.00f, 1.0f);
    c[ImGuiCol_FrameBgActive]  = ImVec4(0.74f, 0.88f, 1.00f, 1.0f);
    c[ImGuiCol_Button]         = Yellow;
    c[ImGuiCol_ButtonHovered]  = ImVec4(1.00f, 0.84f, 0.40f, 1.0f);
    c[ImGuiCol_ButtonActive]   = ImVec4(0.96f, 0.70f, 0.15f, 1.0f);
    c[ImGuiCol_Header]         = ImVec4(0.80f, 0.92f, 1.00f, 1.0f);
    c[ImGuiCol_HeaderHovered]  = ImVec4(0.70f, 0.87f, 1.00f, 1.0f);
    c[ImGuiCol_HeaderActive]   = ImVec4(0.60f, 0.82f, 1.00f, 1.0f);
    c[ImGuiCol_CheckMark]      = Ink;
    c[ImGuiCol_SliderGrab]     = Violet;
    c[ImGuiCol_SliderGrabActive] = AccentHot;
    c[ImGuiCol_TitleBg]        = Sky;
    c[ImGuiCol_TitleBgActive]  = Sky;
    c[ImGuiCol_TitleBgCollapsed] = Sky;
    c[ImGuiCol_Separator]      = ImVec4(0.122f, 0.078f, 0.396f, 0.20f);
    c[ImGuiCol_ScrollbarBg]    = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab]  = ImVec4(0.122f, 0.078f, 0.396f, 0.35f);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.122f, 0.078f, 0.396f, 0.55f);
    c[ImGuiCol_ScrollbarGrabActive]  = ImVec4(0.122f, 0.078f, 0.396f, 0.75f);
}

// ---------------------------------------------------------------------------
// sticker drawing
// ---------------------------------------------------------------------------
void sticker(ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 fill, float radius, float shadow, float border) {
    const ImU32 ink = U32(Ink);
    if (shadow > 0.0f) {
        dl->AddRectFilled(ImVec2(a.x, a.y + shadow), ImVec2(b.x, b.y + shadow), ink, radius);
    }
    dl->AddRectFilled(a, b, fill, radius);
    dl->AddRect(a, b, ink, radius, 0, border);
}

bool stickerButton(const char* id, ImVec2 size, const char* label, ImU32 fill, float fontSize) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton(id, size);
    const bool hov = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const float dy = held ? 3.0f : (hov ? -2.0f : 0.0f);
    const float sh = held ? 2.0f : 5.0f;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 a(p.x, p.y + dy);
    const ImVec2 b(p.x + size.x, p.y + size.y + dy);
    sticker(dl, a, b, fill, 18.0f, sh, 3.0f);
    const ImVec2 ts = displaySize(fontSize, label);
    displayText(dl, ImVec2(a.x + (size.x - ts.x) * 0.5f, a.y + (size.y - ts.y) * 0.5f), fontSize, U32(Ink), label);
    return clicked;
}

void outlinedText(ImDrawList* dl, ImVec2 pos, float size, ImU32 fill, const char* text, float outline) {
    const ImU32 ink = U32(Ink);
    static const float dx[8] = { -1, 0, 1, -1, 1, -1, 0, 1 };
    static const float dy[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };
    displayText(dl, ImVec2(pos.x, pos.y + outline + 3.0f), size, ink, text);
    for (int i = 0; i < 8; ++i) {
        displayText(dl, ImVec2(pos.x + dx[i] * outline, pos.y + dy[i] * outline), size, ink, text);
    }
    displayText(dl, pos, size, fill, text);
}

int rotBegin(ImDrawList* dl) {
    return dl->VtxBuffer.Size;
}

void rotEnd(ImDrawList* dl, int v0, ImVec2 c, float a) {
    const float cs = std::cos(a), sn = std::sin(a);
    for (int i = v0; i < dl->VtxBuffer.Size; ++i) {
        ImVec2& p = dl->VtxBuffer[i].pos;
        const float x = p.x - c.x, y = p.y - c.y;
        p.x = c.x + x * cs - y * sn;
        p.y = c.y + x * sn + y * cs;
    }
}

float wordTags(ImDrawList* dl, ImVec2 tc, const char* const* words, int count, float size) {
    if (count <= 0) return 0.0f;
    if (count > 12) count = 12;
    const ImU32 fills[6] = {
        IM_COL32(255, 255, 255, 255), U32(Yellow), U32(Coral), U32(Teal), U32(Pink), IM_COL32(255, 255, 255, 255)
    };
    const float rots[6] = { -3.0f, 2.0f, -2.0f, 3.0f, -2.0f, 2.0f };
    const float padX = 14.0f, padY = 5.0f, gap = 10.0f;

    float widths[12];
    float total = 0.0f, maxH = 0.0f;
    for (int i = 0; i < count; ++i) {
        const ImVec2 ts = displaySize(size, words[i]);
        widths[i] = ts.x + padX * 2.0f;
        total += widths[i];
        maxH = std::max(maxH, ts.y + padY * 2.0f);
    }
    total += gap * static_cast<float>(count - 1);

    float x = tc.x - total * 0.5f;
    for (int i = 0; i < count; ++i) {
        const ImVec2 a(x, tc.y);
        const ImVec2 b(x + widths[i], tc.y + maxH);
        const ImVec2 ts = displaySize(size, words[i]);
        const int v0 = rotBegin(dl);
        sticker(dl, a, b, fills[i % 6], 12.0f, 4.0f, 3.0f);
        displayText(dl, ImVec2(a.x + padX, a.y + padY), size, U32(Ink), words[i]);
        rotEnd(dl, v0, ImVec2((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f), rots[i % 6] * 0.0174533f);
        (void)ts;
        x += widths[i] + gap;
    }
    return maxH + 8.0f;
}

void doodleBackground(ImDrawList* dl, ImVec2 a, ImVec2 b) {
    dl->AddRectFilled(a, b, U32(Sky));
    static const Icon set[8] = {
        Icon::Pencil, Icon::Heart, Icon::Star, Icon::Palette,
        Icon::Flower, Icon::Brush, Icon::Heart, Icon::Star
    };
    const float cell = 150.0f;
    int iy = 0;
    for (float y = a.y - 20.0f; y < b.y + cell; y += cell, ++iy) {
        int ix = 0;
        for (float x = a.x - 20.0f; x < b.x + cell; x += cell, ++ix) {
            unsigned h = static_cast<unsigned>(ix * 73856093) ^ static_cast<unsigned>(iy * 19349663);
            h ^= h >> 13; h *= 1274126177u; h ^= h >> 16;
            const float jx = static_cast<float>(h & 63) - 32.0f;
            const float jy = static_cast<float>((h >> 6) & 63) - 32.0f;
            const float ang = (static_cast<float>((h >> 12) & 31) - 16.0f) * 0.03f;
            const ImVec2 c(x + 75.0f + jx + ((iy & 1) ? 75.0f : 0.0f), y + 75.0f + jy);
            const int v0 = rotBegin(dl);
            drawIcon(dl, set[(h >> 17) % 8], c, 54.0f, IM_COL32(255, 255, 255, 80));
            rotEnd(dl, v0, c, ang);
        }
    }
}

static float drawPill(ImDrawList* dl, ImVec2 p, const char* text, ImU32 fill) {
    const ImVec2 ts = displaySize(18.0f, text);
    const float w = ts.x + 30.0f, h = 36.0f;
    sticker(dl, p, ImVec2(p.x + w, p.y + h), fill, 18.0f, 3.0f, 2.0f);
    displayText(dl, ImVec2(p.x + 15.0f, p.y + (h - ts.y) * 0.5f), 18.0f, U32(Ink), text);
    return w;
}

bool pageHeader(ImDrawList* dl, int width, const char* const* words, int wordCount,
                const char* pillA, const char* pillB, const char* playerName, int avatar,
                float* headerHeight) {
    const float W = static_cast<float>(width);

    ImGui::SetCursorScreenPos(ImVec2(24.0f, 22.0f));
    const bool back = circleIconButton("##pageBack", Icon::Back, 52.0f);

    const float th = wordTags(dl, ImVec2(W * 0.5f, 26.0f), words, wordCount, 38.0f);
    const float y = 26.0f + th + 4.0f;

    // info pills, centred
    float wA = 0.0f, wB = 0.0f;
    if (pillA) wA = displaySize(18.0f, pillA).x + 30.0f;
    if (pillB) wB = displaySize(18.0f, pillB).x + 30.0f;
    const float gap = (pillA && pillB) ? 12.0f : 0.0f;
    float x = (W - (wA + wB + gap)) * 0.5f;
    if (pillA) { drawPill(dl, ImVec2(x, y), pillA, U32(Yellow)); x += wA + gap; }
    if (pillB) { drawPill(dl, ImVec2(x, y), pillB, IM_COL32(255, 255, 255, 255)); }

    // player chip (top right)
    if (playerName) {
        const ImVec2 ts = displaySize(20.0f, playerName);
        const float w = ts.x + 70.0f, h = 46.0f;
        const ImVec2 a(W - w - 24.0f, 26.0f);
        sticker(dl, a, ImVec2(a.x + w, a.y + h), IM_COL32(255, 255, 255, 255), 23.0f, 3.0f, 3.0f);
        drawAvatar(dl, ImVec2(a.x + 24.0f, a.y + 23.0f), 18.0f, avatar);
        displayText(dl, ImVec2(a.x + 50.0f, a.y + (h - ts.y) * 0.5f), 20.0f, U32(Ink), playerName);
    }

    if (headerHeight) *headerHeight = y + 36.0f + 26.0f;
    return back;
}

bool primaryButton(const char* label, ImVec2 size) {
    if (size.x < 0.0f) size.x = ImGui::GetContentRegionAvail().x;
    else if (size.x == 0.0f) size.x = ImGui::CalcTextSize(label).x + 48.0f;
    if (size.y <= 0.0f) size.y = 48.0f;
    return stickerButton(label, size, label, U32(Yellow), 19.0f);
}

bool secondaryButton(const char* label, ImVec2 size) {
    if (size.x < 0.0f) size.x = ImGui::GetContentRegionAvail().x;
    else if (size.x == 0.0f) size.x = ImGui::CalcTextSize(label).x + 48.0f;
    if (size.y <= 0.0f) size.y = 48.0f;
    return stickerButton(label, size, label, IM_COL32(255, 255, 255, 255), 19.0f);
}

void centeredText(const char* text, const ImVec4& color) {
    float w = ImGui::CalcTextSize(text).x;
    float avail = ImGui::GetContentRegionAvail().x;
    if (avail > w) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail - w) * 0.5f);
    ImGui::TextColored(color, "%s", text);
}

} // namespace theme
} // namespace ui
