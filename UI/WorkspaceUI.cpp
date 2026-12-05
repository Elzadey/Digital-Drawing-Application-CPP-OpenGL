#include "WorkspaceUI.h"
#include "AppTheme.h"
#include "Icons.h"
#include <Imgui/imgui.h>
#include <algorithm>

namespace ui {

namespace {
    const char* modeName(int mode) {
        switch (mode) {
        case PENCIL: return "Pencil";
        case ERASER: return "Eraser";
        case BRUSH_MODE: return "Brush";
        case LINE: return "Line";
        case RECTANGLE: return "Rectangle";
        case CIRCLE: return "Circle";
        case ELLIPSE: return "Ellipse";
        case TRIANGLE: return "Triangle";
        case POLYGON: return "Polygon";
        case ARC: return "Arc";
        case POLYLINE: return "Polyline";
        case BEZIER: return "Bezier curve";
        case BUCKET: return "Fill bucket";
        case MOVE_TOOL: return "Move";
        case SELECT_TOOL: return "Select";
        case TRANSFORM_TOOL: return "Transform";
        case EDIT_SHAPE_TOOL: return "Edit points";
        case EYEDROPPER_TOOL: return "Color picker";
        default: return "Tool";
        }
    }

    struct ToolDef { int mode; Icon icon; };
    const ToolDef kDraw[] = {
        { PENCIL, Icon::Pencil }, { BRUSH_MODE, Icon::Brush }, { ERASER, Icon::Eraser },
        { BUCKET, Icon::Bucket }, { EYEDROPPER_TOOL, Icon::Picker }
    };
    const ToolDef kShapes[] = {
        { LINE, Icon::Line }, { RECTANGLE, Icon::Rect }, { CIRCLE, Icon::Circle },
        { ELLIPSE, Icon::Ellipse }, { TRIANGLE, Icon::Triangle }, { POLYGON, Icon::Polygon },
        { ARC, Icon::Arc }, { POLYLINE, Icon::Polyline }, { BEZIER, Icon::Bezier }
    };
    const ToolDef kEdit[] = {
        { MOVE_TOOL, Icon::Move }, { SELECT_TOOL, Icon::Select },
        { TRANSFORM_TOOL, Icon::Transform }, { EDIT_SHAPE_TOOL, Icon::EditPts }
    };

    void toolGrid(const char* title, const ToolDef* defs, int count, ToolPanelContext& ctx) {
        ImGui::TextColored(theme::InkSoft, "%s", title);
        for (int i = 0; i < count; ++i) {
            if (i % 2 == 1) ImGui::SameLine();
            ImGui::PushID(defs[i].mode);
            if (iconButton("##tool", defs[i].icon, ctx.currentMode == defs[i].mode, 48.0f, modeName(defs[i].mode))) {
                if (ctx.onSelectMode) ctx.onSelectMode(defs[i].mode, ctx.userData);
                else ctx.currentMode = defs[i].mode;
            }
            ImGui::PopID();
        }
        ImGui::Spacing();
    }

    const ImGuiWindowFlags kBarFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                       ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
}

// ---------------------------------------------------------------------------
// Top bar
// ---------------------------------------------------------------------------
void WorkspaceUI::renderTopBar(int windowWidth, const TopBarContext& ctx) const {
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(static_cast<float>(windowWidth), topBarHeight()));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 4.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(1, 1, 1, 1));
    ImGui::Begin("TopBar", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                    ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar |
                                    ImGuiWindowFlags_NoScrollWithMouse);

    {
        const ImVec2 wp = ImGui::GetWindowPos();
        const ImVec2 ws = ImGui::GetWindowSize();
        ImGui::GetWindowDrawList()->AddLine(ImVec2(wp.x, wp.y + ws.y - 1.5f), ImVec2(wp.x + ws.x, wp.y + ws.y - 1.5f),
                                            theme::U32(theme::Ink), 3.0f);
    }
    if (iconButton("##tbHome", Icon::Home, false, 24.0f, "Home") && ctx.onGoHome) ctx.onGoHome(ctx.userData);
    ImGui::SameLine();
    if (iconButton("##tbSave", Icon::Save, false, 24.0f, "Save as PNG") && ctx.onSave) ctx.onSave(ctx.userData);
    if (ctx.showHistory) {
        ImGui::SameLine(0.0f, 14.0f);
        if (iconButton("##tbUndo", Icon::Undo, false, 24.0f, "Undo (Ctrl+Z)") && ctx.onUndo) ctx.onUndo(ctx.userData);
        ImGui::SameLine();
        if (iconButton("##tbRedo", Icon::Redo, false, 24.0f, "Redo (Ctrl+Y)") && ctx.onRedo) ctx.onRedo(ctx.userData);
    }
    ImGui::SameLine(0.0f, 18.0f);
    ImGui::SetCursorPosY(4.0f + (24.0f - ImGui::GetTextLineHeight()) * 0.5f);
    if (ctx.statusTimer > 0.0f && !ctx.status.empty()) ImGui::TextUnformatted(ctx.status.c_str());
    else ImGui::TextDisabled("Paint Studio");

    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(3);
}

// ---------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------
void WorkspaceUI::render(int w, int h, ToolPanelContext& tool, ColorPanelContext& color,
                         LayerPanelContext& layer, AnimationHost host, void* ud) {
    leftToolbar(h, tool);
    rightSidebar(w, h, tool, color, layer, host, ud);
}

void WorkspaceUI::leftToolbar(int h, ToolPanelContext& tool) {
    const float top = topBarHeight();
    ImGui::SetNextWindowPos(ImVec2(0.0f, top));
    ImGui::SetNextWindowSize(ImVec2(126.0f, static_cast<float>(h) - top));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 10.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 8.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(1, 1, 1, 1));
    ImGui::Begin("##LeftTools", nullptr, kBarFlags);

    {
        const ImVec2 wp = ImGui::GetWindowPos();
        const ImVec2 ws = ImGui::GetWindowSize();
        ImGui::GetWindowDrawList()->AddLine(ImVec2(wp.x + ws.x - 1.5f, wp.y), ImVec2(wp.x + ws.x - 1.5f, wp.y + ws.y),
                                            theme::U32(theme::Ink), 3.0f);
    }
    toolGrid("DRAW", kDraw, 5, tool);
    toolGrid("SHAPES", kShapes, 9, tool);
    toolGrid("EDIT", kEdit, 4, tool);

    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(3);
}

void WorkspaceUI::rightSidebar(int w, int h, ToolPanelContext& tool, ColorPanelContext& color,
                               LayerPanelContext& layer, AnimationHost host, void* ud) {
    const float top = topBarHeight();
    const float sideW = 340.0f;
    const float x = static_cast<float>(w) - sideW;
    ImGui::SetNextWindowPos(ImVec2(x < 0.0f ? 0.0f : x, top));
    ImGui::SetNextWindowSize(ImVec2(sideW, static_cast<float>(h) - top));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 12.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(1, 1, 1, 1));
    ImGui::Begin("##RightSidebar", nullptr, kBarFlags);

    {
        const ImVec2 wp = ImGui::GetWindowPos();
        const ImVec2 ws = ImGui::GetWindowSize();
        ImGui::GetWindowDrawList()->AddLine(ImVec2(wp.x + 1.5f, wp.y), ImVec2(wp.x + 1.5f, wp.y + ws.y),
                                            theme::U32(theme::Ink), 3.0f);
    }
    struct Tab { Icon icon; const char* tip; const char* title; };
    static const Tab tabs[6] = {
        { Icon::Sliders,  "Brush & shapes",       "Brush & shapes" },
        { Icon::Palette,  "Color & fill",         "Color & fill" },
        { Icon::Layers,   "Layers & history",     "Layers & history" },
        { Icon::Film,     "Animation",            "Animation" },
        { Icon::Select,   "Selection & transform", "Selection & transform" },
        { Icon::Symmetry, "Symmetry & grid",      "Symmetry & grid" }
    };

    for (int i = 0; i < 6; ++i) {
        if (i > 0) ImGui::SameLine(0.0f, 6.0f);
        ImGui::PushID(i);
        if (iconButton("##tab", tabs[i].icon, tab_ == i, 46.0f, tabs[i].tip)) tab_ = i;
        ImGui::PopID();
    }
    ImGui::Dummy(ImVec2(1, 4));
    theme::heading(tabs[tab_].title, 24.0f, theme::Ink);

    bool showAnimation = false;
    float animY = 0.0f;

    ImGui::BeginChild("##rsBody", ImVec2(0.0f, 0.0f), false);
    switch (tab_) {
    case 0: tabBrush(tool); break;
    case 1: colorPanel_.render(color); break;
    case 2: layerPanel_.render(layer); break;
    case 3:
        ImGui::TextColored(theme::InkSoft, "Frames, playback and GIF export");
        animY = ImGui::GetCursorScreenPos().y + 6.0f;
        showAnimation = true;
        break;
    case 4: tabSelect(tool); break;
    default: tabSymmetry(tool); break;
    }
    ImGui::EndChild();

    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);

    // The timeline is its own ImGui window; draw it after the sidebar so it
    // sits on top of the (empty) Animation tab area.
    if (showAnimation && host) {
        const float hh = std::max(220.0f, static_cast<float>(h) - animY - 8.0f);
        host((x < 0.0f ? 0.0f : x) + 8.0f, animY, sideW - 16.0f, hh, ud);
    }
}

// ---------------------------------------------------------------------------
// Tabs
// ---------------------------------------------------------------------------
void WorkspaceUI::tabBrush(ToolPanelContext& ctx) {
    ImGui::TextColored(theme::Accent, "Active tool: %s", modeName(ctx.currentMode));
    ImGui::Spacing();

    ImGui::TextColored(theme::InkSoft, "SHAPE OPTIONS");
    int sides = ctx.shapeEngine.getPolygonSides();
    if (ImGui::SliderInt("Polygon sides", &sides, 3, 16)) ctx.shapeEngine.setPolygonSides(sides);

    float arcStart = ctx.shapeEngine.getArcStartDeg();
    float arcSweep = ctx.shapeEngine.getArcSweepDeg();
    bool arcChanged = false;
    arcChanged |= ImGui::SliderFloat("Arc start", &arcStart, -180.0f, 180.0f);
    arcChanged |= ImGui::SliderFloat("Arc sweep", &arcSweep, 10.0f, 360.0f);
    if (arcChanged) ctx.shapeEngine.setArcAngles(arcStart, arcSweep);

    ImGui::Dummy(ImVec2(1, 8));
    ImGui::TextColored(theme::InkSoft, "BRUSH");
    BrushSettings bs = ctx.brushEngine.getSettings();
    const char* brushNames[] = {
        "Pencil", "Hard Brush", "Soft Brush", "Airbrush",
        "Marker", "Calligraphy", "Pixel Brush", "Eraser"
    };
    int typeIdx = static_cast<int>(bs.type);
    if (ImGui::Combo("Brush type", &typeIdx, brushNames, 8)) {
        ctx.brushEngine.setBrushType(static_cast<BrushType>(typeIdx));
        bs = ctx.brushEngine.getSettings();
    }

    float size = bs.size, opacity = bs.opacity, hardness = bs.hardness;
    float spacing = bs.spacing, flow = bs.flow, smoothing = bs.smoothing;
    if (ImGui::SliderFloat("Size", &size, 1.0f, 50.0f)) ctx.brushEngine.setSize(size);
    if (ImGui::SliderFloat("Opacity", &opacity, 0.05f, 1.0f)) ctx.brushEngine.setOpacity(opacity);
    if (ImGui::SliderFloat("Hardness", &hardness, 0.05f, 1.0f)) ctx.brushEngine.setHardness(hardness);
    if (ImGui::SliderFloat("Spacing", &spacing, 0.05f, 1.5f)) ctx.brushEngine.setSpacing(spacing);
    if (ImGui::SliderFloat("Flow", &flow, 0.05f, 1.0f)) ctx.brushEngine.setFlow(flow);
    if (ImGui::SliderFloat("Smoothing", &smoothing, 0.0f, 1.0f)) ctx.brushEngine.setSmoothing(smoothing);
}

void WorkspaceUI::tabSelect(ToolPanelContext& ctx) {
    ImGui::Text("Selected strokes: %d", static_cast<int>(ctx.selectionEngine.getSelectedStrokeIndices().size()));
    ImGui::SliderFloat("Grow margin", &ctx.growAmountNdc, 0.01f, 0.25f);
    if (ImGui::Button("Grow selection") && ctx.onApplyGrowSelection) ctx.onApplyGrowSelection(ctx.userData);
    ImGui::SameLine();
    if (ImGui::Button("Clear selection")) ctx.selectionEngine.clearSelection();

    ImGui::Dummy(ImVec2(1, 8));
    ImGui::TextColored(theme::InkSoft, "TRANSFORM");
    ImGui::SliderFloat("Scale X", &ctx.transformScaleX, 0.2f, 2.5f);
    ImGui::SliderFloat("Scale Y", &ctx.transformScaleY, 0.2f, 2.5f);
    ImGui::SliderFloat("Rotate", &ctx.transformRotateDeg, -180.0f, 180.0f);
    ImGui::SliderFloat("Center X", &ctx.repositionTargetX, -1.0f, 1.0f);
    ImGui::SliderFloat("Center Y", &ctx.repositionTargetY, -1.0f, 1.0f);
    if (theme::primaryButton("Apply transform", ImVec2(-1.0f, 40.0f)) && ctx.onApplyTransform) {
        ctx.onApplyTransform(ctx.userData);
    }

    ImGui::Dummy(ImVec2(1, 8));
    ImGui::TextColored(theme::InkSoft, "EDIT POINTS");
    ImGui::InputInt("Point index", &ctx.editPointIndex);
    if (ImGui::Button("Insert midpoint") && ctx.onInsertMidpoint) ctx.onInsertMidpoint(ctx.userData);
}

void WorkspaceUI::tabSymmetry(ToolPanelContext& ctx) {
    bool symH = ctx.drawingEngine.isSymmetryHorizontal();
    bool symV = ctx.drawingEngine.isSymmetryVertical();
    bool snap = ctx.drawingEngine.isSnapEnabled();
    float gridStep = ctx.drawingEngine.getGridStepNdc();

    if (ImGui::Checkbox("Mirror horizontally", &symH)) ctx.drawingEngine.setSymmetryHorizontal(symH);
    if (ImGui::Checkbox("Mirror vertically", &symV)) ctx.drawingEngine.setSymmetryVertical(symV);
    ImGui::Dummy(ImVec2(1, 6));
    if (ImGui::Checkbox("Snap to grid", &snap)) ctx.drawingEngine.setSnapEnabled(snap);
    if (ImGui::SliderFloat("Grid step", &gridStep, 0.02f, 0.4f)) ctx.drawingEngine.setGridStepNdc(gridStep);
}

} // namespace ui
