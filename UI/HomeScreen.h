#pragma once

#include <vector>
#include "AppState.h"
#include "HomePanel.h"   // reuses the existing WorkItem struct

namespace ui {

struct HomeContext {
    const std::vector<WorkItem>& recentWorks;

    void (*onColorTogether)(void* userData) = nullptr;
    void (*onDrawTogether)(void* userData) = nullptr;
    void (*onNewProject)(void* userData) = nullptr;
    void (*onOpenSavedWork)(int workIdx, void* userData) = nullptr;
    void (*onRemoveWork)(int workIdx, void* userData) = nullptr;
    void* userData = nullptr;
};

// "My pictures": everything you saved, as tilted polaroid cards.
class HomeScreen {
public:
    void render(AppState& app, int windowWidth, int windowHeight, HomeContext& ctx);
};

} // namespace ui
