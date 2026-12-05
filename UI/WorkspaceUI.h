#pragma once

#include <string>
#include "ToolPanel.h"
#include "ColorPanel.h"
#include "LayerPanel.h"

namespace ui {

struct TopBarContext {
    bool showHistory;                 // show undo/redo (free canvas only)
    const std::string& status;
    float statusTimer;
    void (*onGoHome)(void* userData);
    void (*onSave)(void* userData);
    void (*onUndo)(void* userData);
    void (*onRedo)(void* userData);
    void* userData;
};

// Called when the Animation tab is open; the host places and draws the
// timeline panel inside the given rectangle.
typedef void (*AnimationHost)(float x, float y, float w, float h, void* userData);

// Drawing workspace layout: slim top bar, icon tool strip on the left,
// icon-tabbed settings sidebar on the right.
class WorkspaceUI {
public:
    static float topBarHeight() { return 32.0f; }

    void renderTopBar(int windowWidth, const TopBarContext& ctx) const;

    void render(int windowWidth, int windowHeight,
                ToolPanelContext& tool, ColorPanelContext& color, LayerPanelContext& layer,
                AnimationHost animationHost, void* hostUserData);

private:
    void leftToolbar(int windowHeight, ToolPanelContext& tool);
    void rightSidebar(int windowWidth, int windowHeight,
                      ToolPanelContext& tool, ColorPanelContext& color, LayerPanelContext& layer,
                      AnimationHost animationHost, void* hostUserData);
    void tabBrush(ToolPanelContext& tool);
    void tabSelect(ToolPanelContext& tool);
    void tabSymmetry(ToolPanelContext& tool);

    ColorPanel colorPanel_;
    LayerPanel layerPanel_;
    int tab_ = 0;
};

} // namespace ui
