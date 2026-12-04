#pragma once

#include <vector>
#include "../../Vector3.h"
#include "../../Color4.h"
#include "../../modes.h"

class ShapeEngine {
public:
    ShapeEngine();

    void setPolygonSides(int sides);
    int getPolygonSides() const;

    void setArcAngles(float startDeg, float sweepDeg);
    float getArcStartDeg() const;
    float getArcSweepDeg() const;

    std::vector<Vector3> generateShape(int mode,
                                       float x0, float y0,
                                       float x1, float y1,
                                       const Color4& col,
                                       float thickness,
                                       int viewportWidth,
                                       int viewportHeight,
                                       const std::vector<Vector3>* controlPts = nullptr) const;

    // Shape editing: find nearest vertex or control point in NDC
    int findNearestPointIndex(const std::vector<Vector3>& pts, float ndcX, float ndcY, float maxRadius = 0.06f) const;
    bool movePointAtIndex(std::vector<Vector3>& pts, int pointIndex, float newNdcX, float newNdcY) const;
    bool insertMidpoint(std::vector<Vector3>& pts, int afterIndex) const;

private:
    int polygonSides_;
    float arcStartDeg_;
    float arcSweepDeg_;
};
