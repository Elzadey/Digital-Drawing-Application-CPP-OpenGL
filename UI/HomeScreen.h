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

class HomeScreen {
public:
    void render(AppState& app, int windowWidth, int windowHeight, HomeContext& ctx);

private:
    enum Tab { Dashboard, MyProjects, Shared, Templates, Settings };
    int tab_ = Dashboard;

    void renderSidebar(AppState& app, float height);
    void renderHero(HomeContext& ctx, float availW);
    void renderProjects(HomeContext& ctx, float availW, bool dashboard);
};

} // namespace ui
