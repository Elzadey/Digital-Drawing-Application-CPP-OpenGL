#include "ShapeEngine.h"
#include <cmath>

namespace {
    const float kPi = 3.14159265f;
}

ShapeEngine::ShapeEngine()
    : polygonSides_(5),
      arcStartDeg_(0.0f),
      arcSweepDeg_(180.0f) {
}

void ShapeEngine::setPolygonSides(int sides) {
    if (sides < 3) sides = 3;
    if (sides > 24) sides = 24;
    polygonSides_ = sides;
}

int ShapeEngine::getPolygonSides() const {
    return polygonSides_;
}

void ShapeEngine::setArcAngles(float startDeg, float sweepDeg) {
    arcStartDeg_ = startDeg;
    arcSweepDeg_ = sweepDeg;
}

float ShapeEngine::getArcStartDeg() const {
    return arcStartDeg_;
}

float ShapeEngine::getArcSweepDeg() const {
    return arcSweepDeg_;
}

std::vector<Vector3> ShapeEngine::generateShape(int mode,
                                              float x0, float y0,
                                              float x1, float y1,
                                              const Color4& col,
                                              float thickness,
                                              int viewportWidth,
                                              int viewportHeight,
                                              const std::vector<Vector3>* controlPts) const {
    std::vector<Vector3> pts;
    float aspect = (viewportHeight > 0)
        ? static_cast<float>(viewportWidth) / static_cast<float>(viewportHeight)
        : 1.0f;
    if (aspect <= 0.0f) aspect = 1.0f;

    if (mode == LINE) {
        pts.push_back(Vector3(x0, y0, 0.0f, col, thickness));
        pts.push_back(Vector3(x1, y1, 0.0f, col, thickness));
    }
    else if (mode == RECTANGLE) {
        pts.push_back(Vector3(x0, y0, 0.0f, col, thickness));
        pts.push_back(Vector3(x1, y0, 0.0f, col, thickness));
        pts.push_back(Vector3(x1, y1, 0.0f, col, thickness));
        pts.push_back(Vector3(x0, y1, 0.0f, col, thickness));
        pts.push_back(Vector3(x0, y0, 0.0f, col, thickness));
    }
    else if (mode == CIRCLE) {
        float dx = x1 - x0;
        float dy = y1 - y0;
        float r = std::sqrt(dx * dx + dy * dy);
        const int steps = 64;
        for (int i = 0; i <= steps; ++i) {
            float a = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(steps);
            float px = x0 + (r * std::cos(a)) / aspect;
            float py = y0 + r * std::sin(a);
            pts.push_back(Vector3(px, py, 0.0f, col, thickness));
        }
    }
    else if (mode == ELLIPSE) {
        float rx = std::fabs(x1 - x0);
        float ry = std::fabs(y1 - y0);
        const int steps = 64;
        for (int i = 0; i <= steps; ++i) {
            float a = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(steps);
            float px = x0 + rx * std::cos(a);
            float py = y0 + ry * std::sin(a);
            pts.push_back(Vector3(px, py, 0.0f, col, thickness));
        }
    }
    else if (mode == TRIANGLE) {
        float topX = 0.5f * (x0 + x1);
        float topY = y0;
        pts.push_back(Vector3(topX, topY, 0.0f, col, thickness));
        pts.push_back(Vector3(x1, y1, 0.0f, col, thickness));
        pts.push_back(Vector3(x0, y1, 0.0f, col, thickness));
        pts.push_back(Vector3(topX, topY, 0.0f, col, thickness));
    }
    else if (mode == POLYGON) {
        float dx = x1 - x0;
        float dy = y1 - y0;
        float r = std::sqrt(dx * dx + dy * dy);
        int sides = polygonSides_ < 3 ? 3 : polygonSides_;
        for (int i = 0; i <= sides; ++i) {
            float a = -0.5f * kPi + (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(sides);
            float px = x0 + (r * std::cos(a)) / aspect;
            float py = y0 + r * std::sin(a);
            pts.push_back(Vector3(px, py, 0.0f, col, thickness));
        }
    }
    else if (mode == ARC) {
        float dx = x1 - x0;
        float dy = y1 - y0;
        float r = std::sqrt(dx * dx + dy * dy);
        float startRad = arcStartDeg_ * (kPi / 180.0f);
        float sweepRad = arcSweepDeg_ * (kPi / 180.0f);
        const int steps = 48;
        for (int i = 0; i <= steps; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(steps);
            float a = startRad + sweepRad * t;
            float px = x0 + (r * std::cos(a)) / aspect;
            float py = y0 + r * std::sin(a);
            pts.push_back(Vector3(px, py, 0.0f, col, thickness));
        }
    }
    else if (mode == POLYLINE) {
        if (controlPts && !controlPts->empty()) {
            for (size_t i = 0; i < controlPts->size(); ++i) {
                pts.push_back(Vector3((*controlPts)[i].x, (*controlPts)[i].y, 0.0f, col, thickness));
            }
            pts.push_back(Vector3(x1, y1, 0.0f, col, thickness));
        }
        else {
            pts.push_back(Vector3(x0, y0, 0.0f, col, thickness));
            pts.push_back(Vector3(x1, y1, 0.0f, col, thickness));
        }
    }
    else if (mode == BEZIER) {
        float cx = 0.5f * (x0 + x1);
        float cy = y0 + 0.5f * (y1 - y0);
        if (controlPts && controlPts->size() >= 2) {
            cx = (*controlPts)[1].x;
            cy = (*controlPts)[1].y;
        }
        const int steps = 40;
        for (int i = 0; i <= steps; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(steps);
            float u = 1.0f - t;
            float px = u * u * x0 + 2.0f * u * t * cx + t * t * x1;
            float py = u * u * y0 + 2.0f * u * t * cy + t * t * y1;
            pts.push_back(Vector3(px, py, 0.0f, col, thickness));
        }
    }

    return pts;
}

int ShapeEngine::findNearestPointIndex(const std::vector<Vector3>& pts, float ndcX, float ndcY, float maxRadius) const {
    int bestIdx = -1;
    float bestDistSq = maxRadius * maxRadius;

    for (size_t i = 0; i < pts.size(); ++i) {
        float dx = ndcX - pts[i].x;
        float dy = ndcY - pts[i].y;
        float dSq = dx * dx + dy * dy;
        if (dSq <= bestDistSq) {
            bestDistSq = dSq;
            bestIdx = static_cast<int>(i);
        }
    }
    return bestIdx;
}

bool ShapeEngine::movePointAtIndex(std::vector<Vector3>& pts, int pointIndex, float newNdcX, float newNdcY) const {
    if (pointIndex < 0 || pointIndex >= static_cast<int>(pts.size())) return false;
    pts[pointIndex].x = newNdcX;
    pts[pointIndex].y = newNdcY;
    return true;
}

bool ShapeEngine::insertMidpoint(std::vector<Vector3>& pts, int afterIndex) const {
    if (afterIndex < 0 || afterIndex + 1 >= static_cast<int>(pts.size())) return false;
    const Vector3& a = pts[afterIndex];
    const Vector3& b = pts[afterIndex + 1];
    Vector3 mid(0.5f * (a.x + b.x), 0.5f * (a.y + b.y), 0.0f, Color4(a.R, a.G, a.B, a.A), a.PointSize);
    pts.insert(pts.begin() + afterIndex + 1, mid);
    return true;
}
