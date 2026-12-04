#include "DrawingEngine.h"
#include <cmath>

DrawingEngine::DrawingEngine()
    : symmetryHorizontal_(false),
    symmetryVertical_(false),
    gridEnabled_(false),
    snapEnabled_(false),
    gridStepNdc_(0.1f) {
}

void DrawingEngine::setSymmetryHorizontal(bool enabled) {
    symmetryHorizontal_ = enabled;
}

bool DrawingEngine::isSymmetryHorizontal() const {
    return symmetryHorizontal_;
}

void DrawingEngine::setSymmetryVertical(bool enabled) {
    symmetryVertical_ = enabled;
}

bool DrawingEngine::isSymmetryVertical() const {
    return symmetryVertical_;
}

void DrawingEngine::setGridEnabled(bool enabled) {
    gridEnabled_ = enabled;
}

bool DrawingEngine::isGridEnabled() const {
    return gridEnabled_;
}

void DrawingEngine::setSnapEnabled(bool enabled) {
    snapEnabled_ = enabled;
}

bool DrawingEngine::isSnapEnabled() const {
    return snapEnabled_;
}

void DrawingEngine::setGridStepNdc(float step) {
    if (step < 0.02f) step = 0.02f;
    if (step > 0.5f) step = 0.5f;
    gridStepNdc_ = step;
}

float DrawingEngine::getGridStepNdc() const {
    return gridStepNdc_;
}

float DrawingEngine::snapCoord(float v) const {
    if (!snapEnabled_ || gridStepNdc_ <= 0.0f) return v;
    return std::round(v / gridStepNdc_) * gridStepNdc_;
}

void DrawingEngine::applyGridSnap(float& ndcX, float& ndcY) const {
    if (!snapEnabled_) return;
    ndcX = snapCoord(ndcX);
    ndcY = snapCoord(ndcY);
}

std::vector<std::vector<Vector3>> DrawingEngine::expandWithSymmetry(const std::vector<Vector3>& stroke) const {
    std::vector<std::vector<Vector3>> result;
    if (stroke.empty()) return result;

    result.push_back(stroke);

    if (symmetryHorizontal_) {
        std::vector<Vector3> hMirrored = stroke;
        for (size_t i = 0; i < hMirrored.size(); ++i) {
            hMirrored[i].y = -hMirrored[i].y;
        }
        result.push_back(hMirrored);
    }

    if (symmetryVertical_) {
        std::vector<Vector3> vMirrored = stroke;
        for (size_t i = 0; i < vMirrored.size(); ++i) {
            vMirrored[i].x = -vMirrored[i].x;
        }
        result.push_back(vMirrored);
    }

    if (symmetryHorizontal_ && symmetryVertical_) {
        std::vector<Vector3> hvMirrored = stroke;
        for (size_t i = 0; i < hvMirrored.size(); ++i) {
            hvMirrored[i].x = -hvMirrored[i].x;
            hvMirrored[i].y = -hvMirrored[i].y;
        }
        result.push_back(hvMirrored);
    }

    return result;
}