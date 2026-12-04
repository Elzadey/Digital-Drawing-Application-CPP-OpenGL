#include "Icons.h"
#include "AppTheme.h"
#include <cmath>

namespace ui {

void drawIcon(ImDrawList* dl, Icon icon, ImVec2 center, float size, ImU32 col) {
    if (!dl) return;
    const float r = size * 0.42f;
    const float thick = (size * 0.08f < 1.8f) ? 1.8f : (size * 0.08f);

    switch (icon) {
    case Icon::Back: {
        dl->AddLine(ImVec2(center.x + r * 0.65f, center.y), ImVec2(center.x - r * 0.65f, center.y), col, thick);
        dl->AddLine(ImVec2(center.x - r * 0.65f, center.y), ImVec2(center.x - r * 0.05f, center.y - r * 0.55f), col, thick);
        dl->AddLine(ImVec2(center.x - r * 0.65f, center.y), ImVec2(center.x - r * 0.05f, center.y + r * 0.55f), col, thick);
        break;
    }
    case Icon::Brush: {
        dl->AddLine(ImVec2(center.x - r * 0.65f, center.y + r * 0.65f),
                    ImVec2(center.x + r * 0.25f, center.y - r * 0.25f), col, thick * 1.3f);
        dl->AddCircleFilled(ImVec2(center.x + r * 0.45f, center.y - r * 0.45f), r * 0.35f, col);
        break;
    }
    case Icon::Pencil: {
        dl->AddLine(ImVec2(center.x - r * 0.6f, center.y + r * 0.6f),
                    ImVec2(center.x + r * 0.55f, center.y - r * 0.55f), col, thick * 1.2f);
        dl->AddCircleFilled(ImVec2(center.x - r * 0.65f, center.y + r * 0.65f), thick * 0.7f, col);
        break;
    }
    case Icon::Palette: {
        dl->AddCircle(center, r * 0.85f, col, 24, thick);
        dl->AddCircleFilled(ImVec2(center.x - r * 0.25f, center.y - r * 0.2f), r * 0.14f, col);
        dl->AddCircleFilled(ImVec2(center.x + r * 0.22f, center.y - r * 0.22f), r * 0.14f, col);
        dl->AddCircleFilled(ImVec2(center.x + r * 0.28f, center.y + r * 0.18f), r * 0.14f, col);
        break;
    }
    case Icon::Home: {
        dl->AddTriangle(ImVec2(center.x, center.y - r * 0.75f),
                        ImVec2(center.x - r * 0.8f, center.y),
                        ImVec2(center.x + r * 0.8f, center.y), col, thick);
        dl->AddRect(ImVec2(center.x - r * 0.52f, center.y),
                    ImVec2(center.x + r * 0.52f, center.y + r * 0.72f), col, 2.0f, 0, thick);
        break;
    }
    case Icon::Layers: {
        dl->AddRect(ImVec2(center.x - r * 0.65f, center.y - r * 0.55f),
                    ImVec2(center.x + r * 0.65f, center.y + r * 0.05f), col, 3.0f, 0, thick);
        dl->AddRect(ImVec2(center.x - r * 0.65f, center.y + r * 0.15f),
                    ImVec2(center.x + r * 0.65f, center.y + r * 0.65f), col, 3.0f, 0, thick);
        break;
    }
    case Icon::Symmetry: {
        dl->AddLine(ImVec2(center.x, center.y - r * 0.8f), ImVec2(center.x, center.y + r * 0.8f), col, thick);
        dl->AddTriangle(ImVec2(center.x - r * 0.15f, center.y),
                        ImVec2(center.x - r * 0.75f, center.y - r * 0.45f),
                        ImVec2(center.x - r * 0.75f, center.y + r * 0.45f), col, thick);
        dl->AddTriangle(ImVec2(center.x + r * 0.15f, center.y),
                        ImVec2(center.x + r * 0.75f, center.y - r * 0.45f),
                        ImVec2(center.x + r * 0.75f, center.y + r * 0.45f), col, thick);
        break;
    }
    case Icon::Sliders:
    default: {
        for (int row = -1; row <= 1; ++row) {
            float y = center.y + row * r * 0.5f;
            dl->AddLine(ImVec2(center.x - r * 0.75f, y), ImVec2(center.x + r * 0.75f, y), col, thick);
            float kx = center.x + row * r * 0.35f;
            dl->AddCircleFilled(ImVec2(kx, y), r * 0.18f, col);
        }
        break;
    }
    }
}

bool iconButton(const char* id, Icon icon, bool active, float size, const char* tooltip) {
    ImGui::PushID(id);
    ImVec2 p0 = ImGui::GetCursorScreenPos();
    bool clicked = ImGui::InvisibleButton("##ibtn", ImVec2(size, size));
    bool hov = ImGui::IsItemHovered();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImU32 bg = active ? theme::U32(theme::Accent)
                      : (hov ? IM_COL32(232, 229, 250, 255) : IM_COL32(255, 255, 255, 235));
    ImU32 fg = active ? IM_COL32_WHITE : theme::U32(theme::Ink);
    dl->AddRectFilled(p0, ImVec2(p0.x + size, p0.y + size), bg, size * 0.32f);
    drawIcon(dl, icon, ImVec2(p0.x + size * 0.5f, p0.y + size * 0.5f), size * 0.65f, fg);

    if (hov && tooltip && tooltip[0] != '\0') {
        ImGui::SetTooltip("%s", tooltip);
    }
    ImGui::PopID();
    return clicked;
}

void drawAvatar(ImDrawList* dl, ImVec2 center, float radius, int animalIdx) {
    if (!dl) return;
    static const ImU32 kBg[kAnimalCount] = {
        IM_COL32(255, 224, 198, 255), IM_COL32(255, 214, 230, 255), IM_COL32(214, 234, 255, 255),
        IM_COL32(236, 214, 194, 255), IM_COL32(246, 224, 255, 255), IM_COL32(224, 216, 255, 255),
        IM_COL32(220, 248, 232, 255), IM_COL32(210, 246, 214, 255), IM_COL32(218, 238, 248, 255),
        IM_COL32(212, 226, 252, 255)
    };
    int idx = ((animalIdx % kAnimalCount) + kAnimalCount) % kAnimalCount;
    dl->AddCircleFilled(center, radius, kBg[idx]);
    dl->AddCircleFilled(ImVec2(center.x - radius * 0.32f, center.y - radius * 0.12f), radius * 0.10f, IM_COL32(35, 35, 50, 255));
    dl->AddCircleFilled(ImVec2(center.x + radius * 0.32f, center.y - radius * 0.12f), radius * 0.10f, IM_COL32(35, 35, 50, 255));
    dl->AddCircleFilled(ImVec2(center.x, center.y + radius * 0.12f), radius * 0.14f, IM_COL32(235, 110, 130, 255));
}

} // namespace ui