#pragma once

#include "../modes.h"
#include "../Engines/BrushEngine/BrushEngine.h"
#include "../Engines/ShapeEngine/ShapeEngine.h"
#include "../Engines/DrawingEngine/DrawingEngine.h"
#include "../Engines/SelectionEngine/SelectionEngine.h"

struct ToolPanelContext {
    bool isArabic;
    int& currentMode;
    BrushEngine& brushEngine;
    ShapeEngine& shapeEngine;
    DrawingEngine& drawingEngine;
    SelectionEngine& selectionEngine;

    float& transformScaleX;
    float& transformScaleY;
    float& transformRotateDeg;
    float& repositionTargetX;
    float& repositionTargetY;
    int& editPointIndex;
    float& growAmountNdc;

    void (*onSelectMode)(int mode, void* userData);
    void (*onApplyTransform)(void* userData);
    void (*onApplyGrowSelection)(void* userData);
    void (*onInsertMidpoint)(void* userData);
    void* userData;
};

class ToolPanel {
public:
    void render(ToolPanelContext& ctx) const;
};
