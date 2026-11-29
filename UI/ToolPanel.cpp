#include "ToolPanel.h"
#include <Imgui/imgui.h>

namespace {
    const char* modeLabel(int mode) {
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
        case BEZIER: return "Bezier Curve";
        case BUCKET: return "Fill Bucket";
        case MOVE_TOOL: return "Move";
        case SELECT_TOOL: return "Select";
        case TRANSFORM_TOOL: return "Transform";
        case EDIT_SHAPE_TOOL: return "Edit Shape";
        case EYEDROPPER_TOOL: return "Color Picker";
        default: return "Custom";
        }
    }
}

void ToolPanel::render(ToolPanelContext& ctx) const {
    ImGui::TextColored(ImVec4(0.45f, 0.85f, 1.0f, 1.0f), "Active Tool: %s", modeLabel(ctx.currentMode));
    ImGui::Separator();

    auto chooseMode = [&](int m) {
        if (ctx.onSelectMode) {
            ctx.onSelectMode(m, ctx.userData);
        }
        else {
            ctx.currentMode = m;
        }
        };

    if (ImGui::CollapsingHeader("Drawing & Coloring Tools", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::Button("Pencil"))       chooseMode(PENCIL);
        ImGui::SameLine();
        if (ImGui::Button("Brush"))        chooseMode(BRUSH_MODE);
        ImGui::SameLine();
        if (ImGui::Button("Eraser"))       chooseMode(ERASER);
        ImGui::SameLine();
        if (ImGui::Button("Fill Bucket"))  chooseMode(BUCKET);

        if (ImGui::Button("Line"))         chooseMode(LINE);
        ImGui::SameLine();
        if (ImGui::Button("Rectangle"))    chooseMode(RECTANGLE);
        ImGui::SameLine();
        if (ImGui::Button("Circle"))       chooseMode(CIRCLE);
        ImGui::SameLine();
        if (ImGui::Button("Ellipse"))      chooseMode(ELLIPSE);

        if (ImGui::Button("Triangle"))     chooseMode(TRIANGLE);
        ImGui::SameLine();
        if (ImGui::Button("Polygon"))      chooseMode(POLYGON);
        ImGui::SameLine();
        if (ImGui::Button("Arc"))          chooseMode(ARC);

        if (ImGui::Button("Polyline"))     chooseMode(POLYLINE);
        ImGui::SameLine();
        if (ImGui::Button("Bezier"))       chooseMode(BEZIER);
        ImGui::SameLine();
        if (ImGui::Button("Picker"))       chooseMode(EYEDROPPER_TOOL);

        int sides = ctx.shapeEngine.getPolygonSides();
        if (ImGui::SliderInt("Polygon Sides", &sides, 3, 16)) {
            ctx.shapeEngine.setPolygonSides(sides);
        }

        float arcStart = ctx.shapeEngine.getArcStartDeg();
        float arcSweep = ctx.shapeEngine.getArcSweepDeg();
        bool arcChanged = false;
        arcChanged |= ImGui::SliderFloat("Arc Start", &arcStart, -180.0f, 180.0f);
        arcChanged |= ImGui::SliderFloat("Arc Sweep", &arcSweep, 10.0f, 360.0f);
        if (arcChanged) {
            ctx.shapeEngine.setArcAngles(arcStart, arcSweep);
        }
    }

    if (ImGui::CollapsingHeader("Brush Settings", ImGuiTreeNodeFlags_DefaultOpen)) {
        BrushSettings bs = ctx.brushEngine.getSettings();
        const char* brushNames[] = {
            "Pencil", "Hard Brush", "Soft Brush", "Airbrush",
            "Marker", "Calligraphy", "Pixel Brush", "Eraser"
        };
        int typeIdx = static_cast<int>(bs.type);
        if (ImGui::Combo("Brush Type", &typeIdx, brushNames, 8)) {
            ctx.brushEngine.setBrushType(static_cast<BrushType>(typeIdx));
            bs = ctx.brushEngine.getSettings();
        }

        float size = bs.size;
        float opacity = bs.opacity;
        float hardness = bs.hardness;
        float spacing = bs.spacing;
        float flow = bs.flow;
        float smoothing = bs.smoothing;

        if (ImGui::SliderFloat("Size", &size, 1.0f, 50.0f)) ctx.brushEngine.setSize(size);
        if (ImGui::SliderFloat("Opacity", &opacity, 0.05f, 1.0f)) ctx.brushEngine.setOpacity(opacity);
        if (ImGui::SliderFloat("Hardness", &hardness, 0.05f, 1.0f)) ctx.brushEngine.setHardness(hardness);
        if (ImGui::SliderFloat("Spacing", &spacing, 0.05f, 1.5f)) ctx.brushEngine.setSpacing(spacing);
        if (ImGui::SliderFloat("Flow", &flow, 0.05f, 1.0f)) ctx.brushEngine.setFlow(flow);
        if (ImGui::SliderFloat("Smoothing", &smoothing, 0.0f, 1.0f)) ctx.brushEngine.setSmoothing(smoothing);
    }

    if (ImGui::CollapsingHeader("Select, Move, Transform & Edit")) {
        if (ImGui::Button("Move"))       chooseMode(MOVE_TOOL);
        ImGui::SameLine();
        if (ImGui::Button("Select"))     chooseMode(SELECT_TOOL);
        ImGui::SameLine();
        if (ImGui::Button("Transform"))  chooseMode(TRANSFORM_TOOL);
        ImGui::SameLine();
        if (ImGui::Button("Edit Pts"))   chooseMode(EDIT_SHAPE_TOOL);

        ImGui::Text("Selected Strokes: %d", static_cast<int>(ctx.selectionEngine.getSelectedStrokeIndices().size()));
        ImGui::SliderFloat("Grow Margin", &ctx.growAmountNdc, 0.01f, 0.25f);
        if (ImGui::Button("Grow Selection") && ctx.onApplyGrowSelection) {
            ctx.onApplyGrowSelection(ctx.userData);
        }
        ImGui::SameLine();
        if (ImGui::Button("Clear Sel")) {
            ctx.selectionEngine.clearSelection();
        }

        ImGui::SliderFloat("Scale X", &ctx.transformScaleX, 0.2f, 2.5f);
        ImGui::SliderFloat("Scale Y", &ctx.transformScaleY, 0.2f, 2.5f);
        ImGui::SliderFloat("Rotate Deg", &ctx.transformRotateDeg, -180.0f, 180.0f);
        ImGui::SliderFloat("Center X", &ctx.repositionTargetX, -1.0f, 1.0f);
        ImGui::SliderFloat("Center Y", &ctx.repositionTargetY, -1.0f, 1.0f);
        if (ImGui::Button("Apply Transform") && ctx.onApplyTransform) {
            ctx.onApplyTransform(ctx.userData);
        }

        ImGui::InputInt("Point Index", &ctx.editPointIndex);
        if (ImGui::Button("Insert Midpoint") && ctx.onInsertMidpoint) {
            ctx.onInsertMidpoint(ctx.userData);
        }
    }

    if (ImGui::CollapsingHeader("Symmetry & Grid Snap")) {
        bool symH = ctx.drawingEngine.isSymmetryHorizontal();
        bool symV = ctx.drawingEngine.isSymmetryVertical();
        bool snap = ctx.drawingEngine.isSnapEnabled();
        float gridStep = ctx.drawingEngine.getGridStepNdc();

        if (ImGui::Checkbox("Symmetry H", &symH)) ctx.drawingEngine.setSymmetryHorizontal(symH);
        ImGui::SameLine();
        if (ImGui::Checkbox("Symmetry V", &symV)) ctx.drawingEngine.setSymmetryVertical(symV);
        if (ImGui::Checkbox("Snap to Grid", &snap)) ctx.drawingEngine.setSnapEnabled(snap);
        if (ImGui::SliderFloat("Grid Step", &gridStep, 0.02f, 0.4f)) ctx.drawingEngine.setGridStepNdc(gridStep);
    }
}