#include "TransformationEngine.h"
#include <cmath>

namespace {
    const float kDegToRad = 3.14159265f / 180.0f;
}

TransformationEngine::TransformationEngine() {
}

void TransformationEngine::computeCenter(const std::vector<Vector3>& pts, float& outCx, float& outCy) const {
    if (pts.empty()) {
        outCx = 0.0f;
        outCy = 0.0f;
        return;
    }

    float minX = pts[0].x, maxX = pts[0].x;
    float minY = pts[0].y, maxY = pts[0].y;
    for (size_t i = 1; i < pts.size(); ++i) {
        if (pts[i].x < minX) minX = pts[i].x;
        if (pts[i].x > maxX) maxX = pts[i].x;
        if (pts[i].y < minY) minY = pts[i].y;
        if (pts[i].y > maxY) maxY = pts[i].y;
    }
    outCx = 0.5f * (minX + maxX);
    outCy = 0.5f * (minY + maxY);
}

void TransformationEngine::movePoints(std::vector<Vector3>& pts, float dx, float dy) const {
    for (size_t i = 0; i < pts.size(); ++i) {
        pts[i].x += dx;
        pts[i].y += dy;
    }
}

void TransformationEngine::repositionPointsToCenter(std::vector<Vector3>& pts, float targetCenterX, float targetCenterY) const {
    if (pts.empty()) return;
    float cx = 0.0f, cy = 0.0f;
    computeCenter(pts, cx, cy);
    movePoints(pts, targetCenterX - cx, targetCenterY - cy);
}

void TransformationEngine::scalePoints(std::vector<Vector3>& pts, float scaleX, float scaleY,
    float pivotX, float pivotY, bool useCenterAsPivot) const {
    if (pts.empty()) return;

    float px = pivotX;
    float py = pivotY;
    if (useCenterAsPivot) {
        computeCenter(pts, px, py);
    }

    for (size_t i = 0; i < pts.size(); ++i) {
        pts[i].x = px + (pts[i].x - px) * scaleX;
        pts[i].y = py + (pts[i].y - py) * scaleY;
    }
}

void TransformationEngine::rotatePoints(std::vector<Vector3>& pts, float angleDeg,
    int viewportWidth, int viewportHeight,
    float pivotX, float pivotY, bool useCenterAsPivot) const {
    if (pts.empty()) return;

    float px = pivotX;
    float py = pivotY;
    if (useCenterAsPivot) {
        computeCenter(pts, px, py);
    }

    float aspect = (viewportHeight > 0)
        ? static_cast<float>(viewportWidth) / static_cast<float>(viewportHeight)
        : 1.0f;
    if (aspect <= 0.0f) aspect = 1.0f;

    float rad = angleDeg * kDegToRad;
    float cosA = std::cos(rad);
    float sinA = std::sin(rad);

    for (size_t i = 0; i < pts.size(); ++i) {
        float dx = (pts[i].x - px) * aspect;
        float dy = (pts[i].y - py);

        float rx = dx * cosA - dy * sinA;
        float ry = dx * sinA + dy * cosA;

        pts[i].x = px + (rx / aspect);
        pts[i].y = py + ry;
    }
}