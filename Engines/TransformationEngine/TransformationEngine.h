#pragma once

#include <vector>
#include "../../Vector3.h"

class TransformationEngine {
public:
    TransformationEngine();

    // Move points by delta in NDC
    void movePoints(std::vector<Vector3>& pts, float dx, float dy) const;

    // Reposition points so their bounding-box center reaches (targetCenterX, targetCenterY)
    void repositionPointsToCenter(std::vector<Vector3>& pts, float targetCenterX, float targetCenterY) const;

    // Scale points around a pivot (or around their center if useCenterAsPivot is true)
    void scalePoints(std::vector<Vector3>& pts, float scaleX, float scaleY,
        float pivotX = 0.0f, float pivotY = 0.0f,
        bool useCenterAsPivot = true) const;

    // Rotate points by angleDeg around pivot (or center), compensating viewport aspect ratio
    void rotatePoints(std::vector<Vector3>& pts, float angleDeg,
        int viewportWidth, int viewportHeight,
        float pivotX = 0.0f, float pivotY = 0.0f,
        bool useCenterAsPivot = true) const;

    void computeCenter(const std::vector<Vector3>& pts, float& outCx, float& outCy) const;
};