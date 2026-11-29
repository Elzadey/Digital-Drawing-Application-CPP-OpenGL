#pragma once

#include <vector>
#include <string>
#include "../Engines/ColorByNumberEngine/ColorByNumberEngine.h"

enum class AppScreen {
    Home,
    FreeCanvas,
    ColorByNumber
};

struct WorkItem {
    std::string title;
    std::string filePath;
    std::string modeLabel;
};

struct HomePanelContext {
    bool isArabic;
    const std::vector<WorkItem>& recentWorks;
    int& selectedCbnTemplate;
    void (*onOpenFreeCanvas)(void* userData);
    void (*onOpenColorByNumber)(int templateIdx, void* userData);
    void (*onOpenSavedWork)(int workIdx, void* userData);
    void (*onRemoveWork)(int workIdx, void* userData);
    void* userData;
};

class HomePanel {
public:
    void render(int windowWidth, int windowHeight, HomePanelContext& ctx) const;
};
