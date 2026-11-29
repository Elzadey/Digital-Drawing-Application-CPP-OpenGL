#include "SelectionEngine.h"
#include <algorithm>
#include <cmath>

namespace {
    float pointToSegDistSq(float px, float py, float ax, float ay, float bx, float by) {
        float vx = bx - ax;
        float vy = by - ay;
        float wx = px - ax;
        float wy = py - ay;
        float lenSq = vx * vx + vy * vy;
        float t = 0.0f;
        if (lenSq > 1e-8f) {
            t = (wx * vx + wy * vy) / lenSq;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
        }
        float projX = ax + t * vx;
        float projY = ay + t * vy;
        float dx = px - projX;
        float dy = py - projY;
        return dx * dx + dy * dy;
    }
}

SelectionEngine::SelectionEngine() {
}

void SelectionEngine::clearSelection() {
    selectedStrokes_.clear();
    selectionRect_.active = false;
    selectionRect_.minX = 0.0f;
    selectionRect_.minY = 0.0f;
    selectionRect_.maxX = 0.0f;
    selectionRect_.maxY = 0.0f;
}

bool SelectionEngine::hasSelectedStrokes() const {
    return !selectedStrokes_.empty();
}

const std::vector<int>& SelectionEngine::getSelectedStrokeIndices() const {
    return selectedStrokes_;
}

bool SelectionEngine::isStrokeSelected(int strokeIndex) const {
    return std::find(selectedStrokes_.begin(), selectedStrokes_.end(), strokeIndex) != selectedStrokes_.end();
}

void SelectionEngine::toggleStrokeSelection(int strokeIndex) {
    if (strokeIndex < 0) return;
    std::vector<int>::iterator it = std::find(selectedStrokes_.begin(), selectedStrokes_.end(), strokeIndex);
    if (it != selectedStrokes_.end()) {
        selectedStrokes_.erase(it);
    }
    else {
        selectedStrokes_.push_back(strokeIndex);
    }
}

void SelectionEngine::selectSingleStroke(int strokeIndex) {
    selectedStrokes_.clear();
    if (strokeIndex >= 0) {
        selectedStrokes_.push_back(strokeIndex);
    }
}

void SelectionEngine::addStrokeToSelection(int strokeIndex) {
    if (strokeIndex >= 0 && !isStrokeSelected(strokeIndex)) {
        selectedStrokes_.push_back(strokeIndex);
    }
}

int SelectionEngine::findStrokeAt(const std::vector<std::vector<Vector3>>& strokes,
    float ndcX, float ndcY, float hitRadius) const {
    int bestIdx = -1;
    float bestDistSq = hitRadius * hitRadius;

    for (size_t i = 0; i < strokes.size(); ++i) {
        const std::vector<Vector3>& pts = strokes[i];
        if (pts.empty()) continue;

        if (pts.size() == 1) {
            float dx = ndcX - pts[0].x;
            float dy = ndcY - pts[0].y;
            float dSq = dx * dx + dy * dy;
            if (dSq <= bestDistSq) {
                bestDistSq = dSq;
                bestIdx = static_cast<int>(i);
            }
        }
        else {
            for (size_t j = 0; j + 1 < pts.size(); ++j) {
                float dSq = pointToSegDistSq(ndcX, ndcY, pts[j].x, pts[j].y, pts[j + 1].x, pts[j + 1].y);
                if (dSq <= bestDistSq) {
                    bestDistSq = dSq;
                    bestIdx = static_cast<int>(i);
                }
            }
        }
    }

    return bestIdx;
}

void SelectionEngine::setSelectionRect(float x0, float y0, float x1, float y1) {
    selectionRect_.minX = (x0 < x1) ? x0 : x1;
    selectionRect_.maxX = (x0 > x1) ? x0 : x1;
    selectionRect_.minY = (y0 < y1) ? y0 : y1;
    selectionRect_.maxY = (y0 > y1) ? y0 : y1;
    selectionRect_.active = true;
}

const SelectionRectNdc& SelectionEngine::getSelectionRect() const {
    return selectionRect_;
}

void SelectionEngine::recomputeBoundsFromStrokes(const std::vector<std::vector<Vector3>>& strokes) {
    bool foundAny = false;
    float minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;

    for (size_t k = 0; k < selectedStrokes_.size(); ++k) {
        int idx = selectedStrokes_[k];
        if (idx < 0 || idx >= static_cast<int>(strokes.size())) continue;
        const std::vector<Vector3>& pts = strokes[idx];
        for (size_t p = 0; p < pts.size(); ++p) {
            if (pts[p].x < minX) minX = pts[p].x;
            if (pts[p].y < minY) minY = pts[p].y;
            if (pts[p].x > maxX) maxX = pts[p].x;
            if (pts[p].y > maxY) maxY = pts[p].y;
            foundAny = true;
        }
    }

    if (foundAny) {
        selectionRect_.minX = minX;
        selectionRect_.minY = minY;
        selectionRect_.maxX = maxX;
        selectionRect_.maxY = maxY;
        selectionRect_.active = true;
    }
}

void SelectionEngine::selectStrokesInRect(const std::vector<std::vector<Vector3>>& strokes,
    float x0, float y0, float x1, float y1,
    bool additive) {
    if (!additive) {
        selectedStrokes_.clear();
    }
    setSelectionRect(x0, y0, x1, y1);

    for (size_t i = 0; i < strokes.size(); ++i) {
        const std::vector<Vector3>& pts = strokes[i];
        if (pts.empty()) continue;

        bool inside = false;
        for (size_t p = 0; p < pts.size(); ++p) {
            if (pts[p].x >= selectionRect_.minX && pts[p].x <= selectionRect_.maxX &&
                pts[p].y >= selectionRect_.minY && pts[p].y <= selectionRect_.maxY) {
                inside = true;
                break;
            }
        }
        if (inside) {
            addStrokeToSelection(static_cast<int>(i));
        }
    }
}

void SelectionEngine::growSelection(const std::vector<std::vector<Vector3>>& strokes, float growAmountNdc) {
    float g = (growAmountNdc < 0.0f) ? 0.0f : growAmountNdc;

    if (!selectionRect_.active && !selectedStrokes_.empty()) {
        recomputeBoundsFromStrokes(strokes);
    }

    if (selectionRect_.active) {
        selectionRect_.minX -= g;
        selectionRect_.minY -= g;
        selectionRect_.maxX += g;
        selectionRect_.maxY += g;

        for (size_t i = 0; i < strokes.size(); ++i) {
            const std::vector<Vector3>& pts = strokes[i];
            if (pts.empty()) continue;
            for (size_t p = 0; p < pts.size(); ++p) {
                if (pts[p].x >= selectionRect_.minX && pts[p].x <= selectionRect_.maxX &&
                    pts[p].y >= selectionRect_.minY && pts[p].y <= selectionRect_.maxY) {
                    addStrokeToSelection(static_cast<int>(i));
                    break;
                }
            }
        }
    }
}