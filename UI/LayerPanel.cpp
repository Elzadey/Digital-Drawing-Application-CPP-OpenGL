#include "LayerPanel.h"
#include <Imgui/imgui.h>
#include <string>

void LayerPanel::render(LayerPanelContext& ctx) const {
    if (ImGui::CollapsingHeader("History & Canvas Actions", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::Button("Back (Undo)") && ctx.onUndo) {
            ctx.onUndo(ctx.userData);
        }
        ImGui::SameLine();
        if (ImGui::Button("After (Redo)") && ctx.onRedo) {
            ctx.onRedo(ctx.userData);
        }
        ImGui::SameLine();
        if (ImGui::Button("Clear") && ctx.onClearAll) {
            ctx.onClearAll(ctx.userData);
        }
        ImGui::SameLine();
        if (ImGui::Button("Save PNG") && ctx.onSavePng) {
            ctx.onSavePng(ctx.userData);
        }
    }

    if (ImGui::CollapsingHeader("Layers", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::Button("+ Add Layer")) {
            ctx.layerEngine.createLayer();
        }
        ImGui::SameLine();
        int activeIdx = ctx.layerEngine.getActiveLayerIndex();
        if (ImGui::Button("- Delete Layer") && ctx.layerEngine.getLayerCount() > 1) {
            ctx.layerEngine.deleteLayer(activeIdx);
            activeIdx = ctx.layerEngine.getActiveLayerIndex();
        }
        ImGui::SameLine();
        if (ImGui::Button("Up")) {
            ctx.layerEngine.moveLayerUp(activeIdx);
        }
        ImGui::SameLine();
        if (ImGui::Button("Down")) {
            ctx.layerEngine.moveLayerDown(activeIdx);
        }

        int count = ctx.layerEngine.getLayerCount();
        for (int i = count - 1; i >= 0; --i) {
            PaintLayer* layer = ctx.layerEngine.getLayer(i);
            if (!layer) continue;

            ImGui::PushID(i);
            bool selected = (i == ctx.layerEngine.getActiveLayerIndex());
            std::string label = layer->name + (selected ? " [Active]" : "");
            if (ImGui::Selectable(label.c_str(), selected)) {
                ctx.layerEngine.setActiveLayerIndex(i);
            }

            bool vis = layer->visible;
            if (ImGui::Checkbox("Visible", &vis)) {
                ctx.layerEngine.setLayerVisible(i, vis);
            }
            ImGui::SameLine();
            bool lockAlpha = layer->alphaLock;
            if (ImGui::Checkbox("Alpha Lock", &lockAlpha)) {
                ctx.layerEngine.setLayerAlphaLock(i, lockAlpha);
            }

            float op = layer->opacity;
            if (ImGui::SliderFloat("Opacity", &op, 0.0f, 1.0f)) {
                ctx.layerEngine.setLayerOpacity(i, op);
            }
            ImGui::Separator();
            ImGui::PopID();
        }
    }
}