#pragma once

#include <vector>
#include "../../Vector3.h"

struct SelectionRectNdc {
    float minX = 0.0f;
    float minY = 0.0f;
    float maxX = 0.0f;
    float maxY = 0.0f;
    bool active = false;
};

class SelectionEngine {
public:
    SelectionEngine();

    void clearSelection();
    bool hasSelectedStrokes() const;
    const std::vector<int>& getSelectedStrokeIndices() const;

    bool isStrokeSelected(int strokeIndex) const;
    void toggleStrokeSelection(int strokeIndex);
    void selectSingleStroke(int strokeIndex);
    void addStrokeToSelection(int strokeIndex);

    // Hit-test & region selection on layer strokes in NDC
    int findStrokeAt(const std::vector<std::vector<Vector3>>& strokes,
        float ndcX, float ndcY, float hitRadius = 0.08f) const;

    void selectStrokesInRect(const std::vector<std::vector<Vector3>>& strokes,
        float x0, float y0, float x1, float y1,
        bool additive = false);

    // Expands selection region & includes nearby strokes within grown margin
    void growSelection(const std::vector<std::vector<Vector3>>& strokes, float growAmountNdc = 0.04f);

    const SelectionRectNdc& getSelectionRect() const;
    void setSelectionRect(float x0, float y0, float x1, float y1);

private:
    void recomputeBoundsFromStrokes(const std::vector<std::vector<Vector3>>& strokes);

    std::vector<int> selectedStrokes_;
    SelectionRectNdc selectionRect_;
};