#pragma once

#include <vector>
#include "../../Vector3.h"
#include "../../Color4.h"
#include "../../modes.h"
#include "../ShapeEngine/ShapeEngine.h"
#include "../BrushEngine/BrushEngine.h"

class DrawingEngine {
public:
    DrawingEngine();

    void setSymmetryHorizontal(bool enabled);
    bool isSymmetryHorizontal() const;

    void setSymmetryVertical(bool enabled);
    bool isSymmetryVertical() const;

    void setGridEnabled(bool enabled);
    bool isGridEnabled() const;

    void setSnapEnabled(bool enabled);
    bool isSnapEnabled() const;

    void setGridStepNdc(float step);
    float getGridStepNdc() const;

    float snapCoord(float v) const;
    void applyGridSnap(float& ndcX, float& ndcY) const;

    // Builds mirrored strokes if horizontal/vertical symmetry is enabled
    std::vector<std::vector<Vector3>> expandWithSymmetry(const std::vector<Vector3>& stroke) const;

private:
    bool symmetryHorizontal_;
    bool symmetryVertical_;
    bool gridEnabled_;
    bool snapEnabled_;
    float gridStepNdc_;
};