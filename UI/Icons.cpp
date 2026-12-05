#include "Icons.h"
#include "AppTheme.h"
#include <algorithm>
#include <cmath>

namespace ui {

void drawIcon(ImDrawList* dl, Icon icon, ImVec2 c, float size, ImU32 col) {
    const float r = size * 0.5f;
    const float th = std::max(1.6f, size * 0.085f);
    auto P = [&](float x, float y) { return ImVec2(c.x + x * r, c.y + y * r); };

    switch (icon) {
    case Icon::Pencil:
        dl->AddLine(P(-0.35f, 0.35f), P(0.62f, -0.62f), col, th * 2.4f);
        dl->AddTriangleFilled(P(-0.9f, 0.9f), P(-0.72f, 0.38f), P(-0.38f, 0.72f), col);
        break;
    case Icon::Brush:
        dl->AddLine(P(0.8f, -0.8f), P(0.1f, -0.1f), col, th * 2.0f);
        dl->AddCircleFilled(P(-0.3f, 0.3f), r * 0.42f, col);
        dl->AddLine(P(-0.9f, 0.95f), P(-0.55f, 0.6f), col, th);
        break;
    case Icon::Eraser: {
        const float a = -0.6f;
        const float ca = std::cos(a), sa = std::sin(a);
        auto Rr = [&](float x, float y) { return P(x * ca - y * sa, x * sa + y * ca); };
        dl->AddQuadFilled(Rr(-0.8f, -0.4f), Rr(-0.1f, -0.4f), Rr(-0.1f, 0.4f), Rr(-0.8f, 0.4f), col);
        dl->AddQuad(Rr(-0.8f, -0.4f), Rr(0.8f, -0.4f), Rr(0.8f, 0.4f), Rr(-0.8f, 0.4f), col, th);
        break;
    }
    case Icon::Bucket:
        dl->AddQuad(P(-0.7f, -0.05f), P(0.0f, -0.75f), P(0.75f, -0.05f), P(0.0f, 0.65f), col, th);
        dl->AddTriangleFilled(P(-0.7f, -0.05f), P(0.75f, -0.05f), P(0.0f, 0.65f), col);
        dl->AddCircleFilled(P(0.82f, 0.5f), r * 0.14f, col);
        break;
    case Icon::Picker:
        dl->AddLine(P(-0.75f, 0.75f), P(0.3f, -0.3f), col, th * 1.6f);
        dl->AddCircleFilled(P(0.58f, -0.58f), r * 0.3f, col);
        dl->AddLine(P(0.3f, -0.85f), P(0.85f, -0.3f), col, th * 1.8f);
        break;
    case Icon::Line:
        dl->AddLine(P(-0.7f, 0.7f), P(0.7f, -0.7f), col, th * 1.2f);
        dl->AddCircleFilled(P(-0.7f, 0.7f), r * 0.14f, col);
        dl->AddCircleFilled(P(0.7f, -0.7f), r * 0.14f, col);
        break;
    case Icon::Rect:
        dl->AddRect(P(-0.75f, -0.55f), P(0.75f, 0.55f), col, r * 0.12f, 0, th);
        break;
    case Icon::Circle:
        dl->AddCircle(c, r * 0.72f, col, 0, th);
        break;
    case Icon::Ellipse: {
        ImVec2 pts[32];
        for (int i = 0; i < 32; ++i) {
            const float t = static_cast<float>(i) / 32.0f * 6.2831853f;
            pts[i] = P(0.85f * std::cos(t), 0.55f * std::sin(t));
        }
        dl->AddPolyline(pts, 32, col, ImDrawFlags_Closed, th);
        break;
    }
    case Icon::Triangle:
        dl->AddTriangle(P(0.0f, -0.75f), P(0.8f, 0.6f), P(-0.8f, 0.6f), col, th);
        break;
    case Icon::Polygon:
        dl->AddNgon(c, r * 0.78f, col, 5, th);
        break;
    case Icon::Arc:
        dl->PathArcTo(P(0.0f, 0.25f), r * 0.75f, 3.45f, 5.97f);
        dl->PathStroke(col, 0, th * 1.2f);
        dl->AddCircleFilled(P(-0.7f, 0.0f), r * 0.12f, col);
        dl->AddCircleFilled(P(0.7f, 0.0f), r * 0.12f, col);
        break;
    case Icon::Polyline: {
        ImVec2 pts[4] = { P(-0.8f, 0.5f), P(-0.3f, -0.4f), P(0.2f, 0.3f), P(0.8f, -0.5f) };
        dl->AddPolyline(pts, 4, col, 0, th);
        for (int i = 0; i < 4; ++i) dl->AddCircleFilled(pts[i], r * 0.12f, col);
        break;
    }
    case Icon::Bezier:
        dl->AddBezierCubic(P(-0.8f, 0.5f), P(-0.3f, -1.0f), P(0.3f, 1.0f), P(0.8f, -0.5f), col, th);
        dl->AddCircleFilled(P(-0.8f, 0.5f), r * 0.13f, col);
        dl->AddCircleFilled(P(0.8f, -0.5f), r * 0.13f, col);
        break;
    case Icon::Move:
        dl->AddLine(P(-0.75f, 0.0f), P(0.75f, 0.0f), col, th);
        dl->AddLine(P(0.0f, -0.75f), P(0.0f, 0.75f), col, th);
        dl->AddTriangleFilled(P(0.0f, -0.98f), P(-0.22f, -0.6f), P(0.22f, -0.6f), col);
        dl->AddTriangleFilled(P(0.0f, 0.98f), P(-0.22f, 0.6f), P(0.22f, 0.6f), col);
        dl->AddTriangleFilled(P(-0.98f, 0.0f), P(-0.6f, -0.22f), P(-0.6f, 0.22f), col);
        dl->AddTriangleFilled(P(0.98f, 0.0f), P(0.6f, -0.22f), P(0.6f, 0.22f), col);
        break;
    case Icon::Select: {
        const float a = 0.75f, b = 0.3f;
        dl->AddLine(P(-a, -a), P(-b, -a), col, th); dl->AddLine(P(-a, -a), P(-a, -b), col, th);
        dl->AddLine(P(a, -a), P(b, -a), col, th);   dl->AddLine(P(a, -a), P(a, -b), col, th);
        dl->AddLine(P(-a, a), P(-b, a), col, th);   dl->AddLine(P(-a, a), P(-a, b), col, th);
        dl->AddLine(P(a, a), P(b, a), col, th);     dl->AddLine(P(a, a), P(a, b), col, th);
        break;
    }
    case Icon::Transform:
        dl->AddRect(P(-0.5f, -0.5f), P(0.5f, 0.5f), col, 0.0f, 0, th);
        dl->AddRectFilled(P(-0.68f, -0.68f), P(-0.32f, -0.32f), col);
        dl->AddRectFilled(P(0.32f, -0.68f), P(0.68f, -0.32f), col);
        dl->AddRectFilled(P(-0.68f, 0.32f), P(-0.32f, 0.68f), col);
        dl->AddRectFilled(P(0.32f, 0.32f), P(0.68f, 0.68f), col);
        break;
    case Icon::EditPts: {
        ImVec2 pts[3] = { P(-0.7f, 0.5f), P(0.0f, -0.5f), P(0.7f, 0.4f) };
        dl->AddPolyline(pts, 3, col, 0, th);
        for (int i = 0; i < 3; ++i) {
            dl->AddCircleFilled(pts[i], r * 0.2f, IM_COL32(255, 255, 255, 255));
            dl->AddCircle(pts[i], r * 0.2f, col, 0, th);
        }
        break;
    }
    case Icon::Sliders:
        for (int i = 0; i < 3; ++i) {
            const float y = -0.55f + 0.55f * i;
            const float x = (i == 0) ? -0.3f : (i == 1 ? 0.35f : -0.05f);
            dl->AddLine(P(-0.8f, y), P(0.8f, y), col, th);
            dl->AddCircleFilled(P(x, y), r * 0.22f, col);
        }
        break;
    case Icon::Palette:
        dl->AddCircle(c, r * 0.85f, col, 0, th);
        dl->AddCircleFilled(P(-0.3f, -0.2f), r * 0.13f, col);
        dl->AddCircleFilled(P(0.1f, -0.45f), r * 0.13f, col);
        dl->AddCircleFilled(P(0.45f, -0.05f), r * 0.13f, col);
        dl->AddCircleFilled(P(0.0f, 0.4f), r * 0.13f, col);
        break;
    case Icon::Layers:
        for (int k = 0; k < 3; ++k) {
            const float y = -0.4f + 0.4f * k;
            dl->AddQuad(P(0.0f, y - 0.38f), P(0.85f, y), P(0.0f, y + 0.38f), P(-0.85f, y), col, th);
        }
        break;
    case Icon::Film:
        dl->AddRect(P(-0.85f, -0.6f), P(0.85f, 0.6f), col, r * 0.18f, 0, th);
        dl->AddTriangleFilled(P(-0.2f, -0.32f), P(-0.2f, 0.32f), P(0.38f, 0.0f), col);
        break;
    case Icon::Symmetry:
        for (int k = 0; k < 4; ++k) {
            const float y0 = -0.85f + 0.45f * k;
            dl->AddLine(P(0.0f, y0), P(0.0f, y0 + 0.28f), col, th);
        }
        dl->AddTriangle(P(-0.15f, -0.5f), P(-0.85f, 0.0f), P(-0.15f, 0.5f), col, th);
        dl->AddTriangleFilled(P(0.15f, -0.5f), P(0.85f, 0.0f), P(0.15f, 0.5f), col);
        break;
    case Icon::Undo:
    case Icon::Redo: {
        const float s = (icon == Icon::Undo) ? 1.0f : -1.0f;
        dl->AddBezierCubic(P(0.7f * s, 0.6f), P(0.85f * s, -0.55f), P(-0.3f * s, -0.65f), P(-0.5f * s, 0.0f), col, th * 1.3f);
        dl->AddTriangleFilled(P(-0.9f * s, -0.05f), P(-0.1f * s, -0.05f), P(-0.5f * s, 0.55f), col);
        break;
    }
    case Icon::Home:
        dl->AddTriangleFilled(P(0.0f, -0.85f), P(-0.95f, -0.05f), P(0.95f, -0.05f), col);
        dl->AddRectFilled(P(-0.62f, -0.05f), P(0.62f, 0.8f), col, r * 0.06f);
        break;
    case Icon::Save:
        dl->AddRect(P(-0.75f, -0.75f), P(0.75f, 0.75f), col, r * 0.12f, 0, th);
        dl->AddRectFilled(P(-0.4f, -0.75f), P(0.3f, -0.2f), col);
        dl->AddRect(P(-0.4f, 0.15f), P(0.4f, 0.75f), col, 0.0f, 0, th);
        break;
    case Icon::Back:
        dl->AddLine(P(0.7f, 0.0f), P(-0.7f, 0.0f), col, th * 1.3f);
        dl->AddLine(P(-0.7f, 0.0f), P(-0.1f, -0.6f), col, th * 1.3f);
        dl->AddLine(P(-0.7f, 0.0f), P(-0.1f, 0.6f), col, th * 1.3f);
        break;
    case Icon::Heart:
        dl->PathLineTo(P(0.0f, 0.8f));
        dl->PathBezierCubicCurveTo(P(-1.1f, 0.0f), P(-0.7f, -0.9f), P(0.0f, -0.35f));
        dl->PathBezierCubicCurveTo(P(0.7f, -0.9f), P(1.1f, 0.0f), P(0.0f, 0.8f));
        dl->PathStroke(col, ImDrawFlags_Closed, th);
        break;
    case Icon::Star: {
        for (int i = 0; i < 10; ++i) {
            const float ang = -1.5708f + static_cast<float>(i) * 0.62832f;
            const float rad = (i % 2 == 0) ? 0.95f : 0.42f;
            dl->PathLineTo(P(rad * std::cos(ang), rad * std::sin(ang)));
        }
        dl->PathStroke(col, ImDrawFlags_Closed, th);
        break;
    }
    case Icon::Flower: {
        for (int i = 0; i < 5; ++i) {
            const float ang = static_cast<float>(i) * 1.25664f - 1.5708f;
            dl->AddCircle(P(0.5f * std::cos(ang), 0.5f * std::sin(ang)), r * 0.34f, col, 0, th);
        }
        dl->AddCircle(c, r * 0.2f, col, 0, th);
        break;
    }
    }
}

bool circleIconButton(const char* id, Icon icon, float size) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton(id, ImVec2(size, size));
    const bool hov = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float dy = held ? 2.0f : (hov ? -1.0f : 0.0f);
    const ImVec2 c(p.x + size * 0.5f, p.y + size * 0.5f + dy);
    const ImU32 ink = theme::U32(theme::Ink);
    dl->AddCircleFilled(ImVec2(c.x, c.y + (held ? 1.0f : 4.0f)), size * 0.5f, ink);
    dl->AddCircleFilled(c, size * 0.5f, IM_COL32(255, 255, 255, 255));
    dl->AddCircle(c, size * 0.5f, ink, 0, 3.0f);
    drawIcon(dl, icon, c, size * 0.5f, ink);
    return clicked;
}

bool iconButton(const char* id, Icon icon, bool active, float size, const char* tooltip) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton(id, ImVec2(size, size));
    const bool hov = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const bool big = size >= 34.0f;
    const float dy = held ? 2.0f : (hov ? -1.0f : 0.0f);
    const float shadow = big ? (held ? 1.0f : 4.0f) : 0.0f;
    const ImVec2 a(p.x, p.y + dy);
    const ImVec2 b(p.x + size, p.y + size + dy);
    const ImU32 fill = active ? theme::U32(theme::Yellow)
                              : (hov ? IM_COL32(255, 247, 214, 255) : IM_COL32(255, 255, 255, 255));
    theme::sticker(dl, a, b, fill, size * 0.28f, shadow, big ? 3.0f : 2.0f);
    drawIcon(dl, icon, ImVec2((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f), size * 0.52f, theme::U32(theme::Ink));
    if (hov && tooltip) ImGui::SetTooltip("%s", tooltip);
    return clicked;
}

const char* animalName(int id) {
    static const char* names[kAnimalCount] = {
        "Fox", "Bunny", "Bear", "Cat", "Panda", "Frog", "Penguin", "Octopus", "Whale", "Unicorn"
    };
    id = ((id % kAnimalCount) + kAnimalCount) % kAnimalCount;
    return names[id];
}

void drawAvatar(ImDrawList* dl, ImVec2 c, float r, int id) {
    auto P = [&](float x, float y) { return ImVec2(c.x + x * r, c.y + y * r); };
    auto C = [](int R, int G, int B) { return IM_COL32(R, G, B, 255); };
    const ImU32 ink = C(31, 20, 101);
    const ImU32 white = C(255, 255, 255);
    const float th = std::max(1.5f, r * 0.045f);
    id = ((id % kAnimalCount) + kAnimalCount) % kAnimalCount;

    const ImU32 bgs[kAnimalCount] = {
        C(196, 222, 176), C(255, 228, 196), C(176, 206, 232), C(226, 206, 232), C(206, 230, 206),
        C(220, 238, 196), C(190, 220, 240), C(248, 206, 220), C(184, 228, 230), C(238, 220, 248)
    };
    dl->AddCircleFilled(c, r, bgs[id]);
    dl->AddCircle(c, r, ink, 0, th * 1.4f);

    auto disc = [&](float x, float y, float rad, ImU32 col) {
        dl->AddCircleFilled(P(x, y), rad * r, col);
        dl->AddCircle(P(x, y), rad * r, ink, 0, th);
    };
    auto dot = [&](float x, float y, float rad, ImU32 col) {
        dl->AddCircleFilled(P(x, y), rad * r, col);
    };
    auto eyes = [&](float y, float dx, float rad) {
        dot(-dx, y, rad, ink);
        dot(dx, y, rad, ink);
    };
    auto tri = [&](float x1, float y1, float x2, float y2, float x3, float y3, ImU32 col) {
        dl->AddTriangleFilled(P(x1, y1), P(x2, y2), P(x3, y3), col);
        dl->AddTriangle(P(x1, y1), P(x2, y2), P(x3, y3), ink, th);
    };

    switch (id) {
    case 0: { // fox
        const ImU32 O = C(238, 130, 52), cream = C(252, 238, 218);
        tri(-0.68f, -0.05f, -0.62f, -0.9f, -0.12f, -0.5f, O);
        tri(0.68f, -0.05f, 0.62f, -0.9f, 0.12f, -0.5f, O);
        disc(0.0f, 0.12f, 0.64f, O);
        dot(0.0f, 0.46f, 0.3f, cream);
        eyes(0.02f, 0.26f, 0.07f);
        dot(0.0f, 0.36f, 0.075f, ink);
        break;
    }
    case 1: { // bunny
        const ImU32 cream = C(252, 240, 228), pink = C(250, 172, 192);
        dl->AddRectFilled(P(-0.46f, -0.98f), P(-0.14f, -0.3f), cream, r * 0.15f);
        dl->AddRect(P(-0.46f, -0.98f), P(-0.14f, -0.3f), ink, r * 0.15f, 0, th);
        dl->AddRectFilled(P(0.14f, -0.98f), P(0.46f, -0.3f), cream, r * 0.15f);
        dl->AddRect(P(0.14f, -0.98f), P(0.46f, -0.3f), ink, r * 0.15f, 0, th);
        dl->AddRectFilled(P(-0.38f, -0.85f), P(-0.22f, -0.4f), pink, r * 0.08f);
        dl->AddRectFilled(P(0.22f, -0.85f), P(0.38f, -0.4f), pink, r * 0.08f);
        disc(0.0f, 0.16f, 0.6f, cream);
        eyes(0.1f, 0.24f, 0.07f);
        dot(0.0f, 0.3f, 0.07f, pink);
        break;
    }
    case 2: { // bear
        const ImU32 br = C(160, 106, 66), tan = C(226, 192, 152);
        disc(-0.5f, -0.42f, 0.24f, br);
        disc(0.5f, -0.42f, 0.24f, br);
        disc(0.0f, 0.12f, 0.66f, br);
        dot(0.0f, 0.38f, 0.27f, tan);
        eyes(0.0f, 0.26f, 0.07f);
        dot(0.0f, 0.3f, 0.08f, ink);
        break;
    }
    case 3: { // cat
        const ImU32 g = C(176, 176, 192), pk = C(250, 170, 190);
        tri(-0.66f, -0.05f, -0.58f, -0.92f, -0.1f, -0.48f, g);
        tri(0.66f, -0.05f, 0.58f, -0.92f, 0.1f, -0.48f, g);
        disc(0.0f, 0.15f, 0.64f, g);
        eyes(0.08f, 0.26f, 0.07f);
        tri(-0.07f, 0.26f, 0.07f, 0.26f, 0.0f, 0.36f, pk);
        dl->AddLine(P(-0.92f, 0.22f), P(-0.45f, 0.3f), ink, th * 0.8f);
        dl->AddLine(P(-0.92f, 0.42f), P(-0.45f, 0.38f), ink, th * 0.8f);
        dl->AddLine(P(0.92f, 0.22f), P(0.45f, 0.3f), ink, th * 0.8f);
        dl->AddLine(P(0.92f, 0.42f), P(0.45f, 0.38f), ink, th * 0.8f);
        break;
    }
    case 4: { // panda
        disc(-0.52f, -0.45f, 0.23f, ink);
        disc(0.52f, -0.45f, 0.23f, ink);
        disc(0.0f, 0.14f, 0.66f, white);
        dot(-0.27f, 0.08f, 0.17f, ink);
        dot(0.27f, 0.08f, 0.17f, ink);
        dot(-0.27f, 0.06f, 0.06f, white);
        dot(0.27f, 0.06f, 0.06f, white);
        dot(0.0f, 0.34f, 0.08f, ink);
        break;
    }
    case 5: { // frog
        const ImU32 gr = C(112, 192, 96);
        disc(0.0f, 0.2f, 0.66f, gr);
        disc(-0.36f, -0.42f, 0.25f, gr);
        disc(0.36f, -0.42f, 0.25f, gr);
        dot(-0.36f, -0.42f, 0.14f, white);
        dot(0.36f, -0.42f, 0.14f, white);
        dot(-0.36f, -0.42f, 0.07f, ink);
        dot(0.36f, -0.42f, 0.07f, ink);
        dl->AddBezierCubic(P(-0.35f, 0.35f), P(-0.15f, 0.6f), P(0.15f, 0.6f), P(0.35f, 0.35f), ink, th);
        break;
    }
    case 6: { // penguin
        const ImU32 nv = C(62, 72, 104), org = C(250, 170, 60);
        disc(0.0f, 0.1f, 0.68f, nv);
        dot(0.0f, 0.34f, 0.42f, white);
        dot(-0.2f, 0.0f, 0.2f, white);
        dot(0.2f, 0.0f, 0.2f, white);
        eyes(0.0f, 0.2f, 0.06f);
        tri(-0.1f, 0.14f, 0.1f, 0.14f, 0.0f, 0.3f, org);
        break;
    }
    case 7: { // octopus
        const ImU32 pk = C(240, 150, 172);
        for (int k = 0; k < 4; ++k) disc(-0.48f + 0.32f * static_cast<float>(k), 0.6f, 0.17f, pk);
        disc(0.0f, -0.05f, 0.6f, pk);
        eyes(0.05f, 0.22f, 0.075f);
        dl->AddBezierCubic(P(-0.15f, 0.25f), P(-0.05f, 0.35f), P(0.05f, 0.35f), P(0.15f, 0.25f), ink, th);
        break;
    }
    case 8: { // whale
        const ImU32 bl = C(92, 162, 216), belly = C(226, 240, 250), spray = C(220, 240, 255);
        tri(0.5f, -0.3f, 0.92f, -0.8f, 0.92f, -0.1f, bl);
        disc(0.0f, 0.14f, 0.64f, bl);
        dot(0.0f, 0.4f, 0.34f, belly);
        eyes(0.02f, 0.25f, 0.07f);
        dl->AddLine(P(0.0f, -0.5f), P(0.0f, -0.74f), spray, th * 1.5f);
        dot(-0.12f, -0.8f, 0.07f, spray);
        dot(0.12f, -0.8f, 0.07f, spray);
        break;
    }
    default: { // unicorn
        const ImU32 wh = C(252, 246, 252), pk = C(246, 170, 206), gold = C(255, 212, 84);
        dot(-0.52f, -0.05f, 0.26f, pk);
        dot(0.52f, -0.05f, 0.26f, pk);
        tri(-0.5f, -0.2f, -0.45f, -0.78f, -0.12f, -0.5f, wh);
        tri(0.5f, -0.2f, 0.45f, -0.78f, 0.12f, -0.5f, wh);
        tri(0.0f, -0.95f, -0.14f, -0.5f, 0.14f, -0.5f, gold);
        disc(0.0f, 0.15f, 0.6f, wh);
        eyes(0.1f, 0.24f, 0.07f);
        dot(-0.38f, 0.3f, 0.09f, pk);
        dot(0.38f, 0.3f, 0.09f, pk);
        break;
    }
    }
}

} // namespace ui
