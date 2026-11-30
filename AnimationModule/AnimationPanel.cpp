#include "AnimationPanel.h"

#include <algorithm>
#include <string>

#include <Imgui/imgui.h>

namespace animation {

AnimationPanel::AnimationPanel()
    : showFpsError_(false),
      gifExportRequested_(false) {
}

bool AnimationPanel::render(AnimationEngine& animation, LayerEngine& liveDrawingState) {
    return renderImpl(animation, &liveDrawingState, nullptr);
}

bool AnimationPanel::render(AnimationEngine& animation, ColorByNumberEngine& coloringEngine) {
    return renderImpl(animation, nullptr, &coloringEngine);
}

bool AnimationPanel::consumeGifExportRequest() {
    const bool requested = gifExportRequested_;
    gifExportRequested_ = false;
    return requested;
}

bool AnimationPanel::renderImpl(AnimationEngine& animation,
                                LayerEngine* liveDrawingState,
                                ColorByNumberEngine* coloringEngine) {
    if (liveDrawingState) animation.activateTimeline(*liveDrawingState);
    else animation.activateTimeline(*coloringEngine);

    bool canvasStateChanged = false;
    const int selectedIndex = animation.getSelectedFrameIndex();
    const std::size_t frameCount = animation.getFrameCount();

    const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
    const float panelWidth = std::max(320.0f, displaySize.x - 380.0f);
    const float panelHeight = 190.0f;
    ImGui::SetNextWindowPos(
        ImVec2(12.0f, std::max(40.0f, displaySize.y - panelHeight - 12.0f)),
        ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(panelWidth, panelHeight), ImGuiCond_FirstUseEver);
    ImGui::Begin("Animation Timeline");
    ImGui::Text("Current frame: %s",
                selectedIndex >= 0 ? std::to_string(selectedIndex + 1).c_str() : "--");

    if (ImGui::Button("Add Frame")) {
        canvasStateChanged = liveDrawingState
            ? animation.addFrame(*liveDrawingState)
            : animation.addFrame(*coloringEngine);
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(frameCount == 0);
    if (ImGui::Button("Duplicate Frame")) {
        canvasStateChanged = liveDrawingState
            ? animation.duplicateSelectedFrame(*liveDrawingState)
            : animation.duplicateSelectedFrame(*coloringEngine);
    }
    ImGui::SameLine();
    if (ImGui::Button("Delete Frame")) {
        canvasStateChanged = liveDrawingState
            ? animation.deleteSelectedFrame(*liveDrawingState)
            : animation.deleteSelectedFrame(*coloringEngine);
    }
    ImGui::EndDisabled();

    ImGui::Separator();
    if (frameCount == 0) {
        ImGui::TextDisabled("No frames. Add a frame to begin.");
    }
    else {
        const float buttonWidth = 48.0f;
        const float spacing = ImGui::GetStyle().ItemSpacing.x;
        const float availableWidth = ImGui::GetContentRegionAvail().x;
        const int framesPerRow = std::max(
            1, static_cast<int>((availableWidth + spacing) / (buttonWidth + spacing)));

        for (std::size_t i = 0; i < frameCount; ++i) {
            ImGui::PushID(static_cast<int>(i));
            const bool isSelected = static_cast<int>(i) == animation.getSelectedFrameIndex();
            if (isSelected) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.48f, 0.78f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.26f, 0.56f, 0.88f, 1.0f));
            }

            const std::string label = std::to_string(i + 1);
            if (ImGui::Button(label.c_str(), ImVec2(buttonWidth, 32.0f))) {
                const bool selected = liveDrawingState
                    ? animation.selectFrame(i, *liveDrawingState)
                    : animation.selectFrame(i, *coloringEngine);
                if (selected) {
                    canvasStateChanged = true;
                }
            }

            if (isSelected) {
                ImGui::PopStyleColor(2);
            }
            ImGui::PopID();

            if ((i + 1) % static_cast<std::size_t>(framesPerRow) != 0 &&
                i + 1 < frameCount) {
                ImGui::SameLine();
            }
        }
    }

    ImGui::Separator();
    if (ImGui::Button("Play")) {
        const int previousIndex = animation.getSelectedFrameIndex();
        const bool started = liveDrawingState
            ? animation.play(*liveDrawingState)
            : animation.play(*coloringEngine);
        if (started &&
            animation.getSelectedFrameIndex() != previousIndex) {
            canvasStateChanged = true;
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Pause")) {
        animation.pause();
    }
    ImGui::SameLine();
    if (ImGui::Button("Stop")) {
        const bool stopped = liveDrawingState
            ? animation.stop(*liveDrawingState)
            : animation.stop(*coloringEngine);
        if (stopped) {
            canvasStateChanged = true;
        }
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(frameCount == 0);
    if (ImGui::Button("Save GIF")) {
        gifExportRequested_ = true;
    }
    ImGui::EndDisabled();

    bool loopValue = animation.isLooping();
    if (ImGui::Checkbox("Loop", &loopValue)) {
        animation.setLooping(loopValue);
    }

    int requestedFps = animation.getFramesPerSecond();
    ImGui::SetNextItemWidth(100.0f);
    if (ImGui::InputInt("FPS", &requestedFps)) {
        showFpsError_ = !animation.setFramesPerSecond(requestedFps);
    }
    if (showFpsError_) {
        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.30f, 1.0f),
                           "FPS must be between %d and %d.",
                           AnimationEngine::MinimumFramesPerSecond,
                           AnimationEngine::MaximumFramesPerSecond);
    }
    if (animation.getSelectedFrameIndex() >= 0) {
        ImGui::Text("Frame %d / %d", animation.getSelectedFrameIndex() + 1,
                    static_cast<int>(animation.getFrameCount()));
    }
    else {
        ImGui::TextUnformatted("Frame -- / 0");
    }
    if (animation.isPlaying()) {
        ImGui::SameLine();
        ImGui::TextUnformatted("Playing");
    }
    else if (animation.isPaused()) {
        ImGui::SameLine();
        ImGui::TextUnformatted("Paused");
    }

    ImGui::End();
    return canvasStateChanged;
}

} // namespace animation
