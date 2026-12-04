#include "ThumbCache.h"
#include "AppTheme.h"
#include <string>

namespace ui {

int imageTile(const char* id, ImVec2 size, const std::string& imagePath, const TileOptions& opts) {
    (void)imagePath;
    ImGui::PushID(id);
    ImVec2 p0 = ImGui::GetCursorScreenPos();
    bool clicked = ImGui::InvisibleButton("##tile", size);
    bool hov = ImGui::IsItemHovered();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    float lift = hov ? -2.0f : 0.0f;
    ImVec2 r0(p0.x, p0.y + lift);
    ImVec2 r1(p0.x + size.x, p0.y + size.y + lift);

    dl->AddRectFilled(r0, r1, opts.tint, opts.rounding);
    dl->AddRect(r0, r1, hov ? theme::U32(theme::Accent) : IM_COL32(215, 212, 235, 255), opts.rounding, 0, hov ? 2.0f : 1.0f);

    if (opts.badge && opts.badge[0] != '\0') {
        ImVec2 bs = ImGui::CalcTextSize(opts.badge);
        ImVec2 b0(r1.x - bs.x - 22.0f, r0.y + 10.0f);
        ImVec2 b1(r1.x - 10.0f, r0.y + 10.0f + bs.y + 8.0f);
        dl->AddRectFilled(b0, b1, IM_COL32(255, 255, 255, 230), 10.0f);
        dl->AddText(ImVec2(b0.x + 6.0f, b0.y + 4.0f), theme::U32(theme::Ink), opts.badge);
    }

    if (opts.label && opts.label[0] != '\0') {
        float yText = r1.y - 34.0f - ((opts.sublabel && opts.sublabel[0] != '\0') ? 18.0f : 0.0f);
        dl->AddText(ImVec2(r0.x + 14.0f, yText), theme::U32(theme::Ink), opts.label);
    }
    if (opts.sublabel && opts.sublabel[0] != '\0') {
        dl->AddText(ImVec2(r0.x + 14.0f, r1.y - 22.0f), theme::U32(theme::InkSoft), opts.sublabel);
    }

    int result = clicked ? 1 : 0;
    if (opts.showRemove) {
        ImVec2 x0(r1.x - 32.0f, r0.y + 10.0f);
        ImVec2 x1(r1.x - 10.0f, r0.y + 32.0f);
        bool xHov = ImGui::IsMouseHoveringRect(x0, x1);
        dl->AddCircleFilled(ImVec2((x0.x + x1.x) * 0.5f, (x0.y + x1.y) * 0.5f), 11.0f,
                            xHov ? IM_COL32(220, 70, 90, 255) : IM_COL32(255, 255, 255, 220));
        dl->AddText(ImVec2(x0.x + 7.0f, x0.y + 3.0f), xHov ? IM_COL32_WHITE : theme::U32(theme::Ink), "x");
        if (clicked && xHov) result = 2;
    }

    ImGui::PopID();
    return result;
}

} // namespace ui