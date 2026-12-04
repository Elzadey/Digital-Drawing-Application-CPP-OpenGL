#pragma once

#include "../Engines/LayerEngine/LayerEngine.h"
#include "../Engines/HistoryEngine/HistoryEngine.h"

struct LayerPanelContext {
    bool isArabic;
    LayerEngine& layerEngine;
    HistoryEngine& historyEngine;

    void (*onUndo)(void* userData);
    void (*onRedo)(void* userData);
    void (*onClearAll)(void* userData);
    void (*onSavePng)(void* userData);
    void* userData;
};

class LayerPanel {
public:
    void render(LayerPanelContext& ctx) const;
};
