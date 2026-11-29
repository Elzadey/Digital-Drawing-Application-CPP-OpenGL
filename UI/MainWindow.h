#pragma once

#include <string>
#include "ToolPanel.h"
#include "ColorPanel.h"
#include "LayerPanel.h"
#include "HomePanel.h"
#include "../Engines/ColorByNumberEngine/ColorByNumberEngine.h"

struct ColorByNumberUiContext {
    bool isArabic;
    ColorByNumberEngine& cbnEngine;
    void (*onSelectTemplate)(int idx, void* userData);
    void (*onResetProgress)(void* userData);
    void (*onSaveWork)(void* userData);
    void (*onGoHome)(void* userData);
    void* userData;
};

class MainWindow {
public:
    void renderTopBar(int windowWidth,
                      bool& isArabic,
                      AppScreen currentScreen,
                      const std::string& statusMessage,
                      float statusTimer,
                      void (*onGoHome)(void* userData),
                      void (*onSaveWork)(void* userData),
                      void* userData) const;

    void renderCanvasSidebar(int windowWidth,
                             bool& isArabic,
                             ToolPanelContext& toolCtx,
                             ColorPanelContext& colorCtx,
                             LayerPanelContext& layerCtx) const;

    void renderColorByNumberPanel(int windowWidth,
                                  ColorByNumberUiContext& cbnCtx) const;

private:
    ToolPanel toolPanel_;
    ColorPanel colorPanel_;
    LayerPanel layerPanel_;
};
