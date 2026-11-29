#include "ColoringEngine.h"
#include "../ColorManagementEngine/ColorManagementEngine.h"
#include <queue>
#include <utility>
#include <cmath>
#include <algorithm>

namespace {
    const float kPi = 3.14159265f;
}

ColoringEngine::ColoringEngine() {
}

unsigned char ColoringEngine::toByte(float v) {
    return ColorManagementEngine::floatToByte(v);
}

float ColoringEngine::clamp01(float v) {
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

Color4 ColoringEngine::sampleGradient(const GradientSettings& grad, float t) {
    float u = clamp01(t);

    if (grad.stops.empty()) {
        return Color4(u, u, u, 1.0f);
    }
    if (grad.stops.size() == 1 || u <= grad.stops.front().position) {
        return grad.stops.front().color;
    }
    if (u >= grad.stops.back().position) {
        return grad.stops.back().color;
    }

    for (size_t i = 0; i + 1 < grad.stops.size(); ++i) {
        float p0 = grad.stops[i].position;
        float p1 = grad.stops[i + 1].position;
        if (u >= p0 && u <= p1) {
            float span = p1 - p0;
            float localT = (span > 1e-6f) ? ((u - p0) / span) : 0.0f;
            const Color4& c0 = grad.stops[i].color;
            const Color4& c1 = grad.stops[i + 1].color;
            return Color4(
                c0.R + localT * (c1.R - c0.R),
                c0.G + localT * (c1.G - c0.G),
                c0.B + localT * (c1.B - c0.B),
                c0.A + localT * (c1.A - c0.A)
            );
        }
    }

    return grad.stops.back().color;
}

Color4 ColoringEngine::applyPatternIfNeeded(const Color4& baseCol, int x, int y, const FillOptions& opts) {
    if (opts.pattern == PatternType::None) {
        return baseCol;
    }

    int scale = (opts.patternScale < 2) ? 2 : opts.patternScale;
    float tint = 1.0f;

    if (opts.pattern == PatternType::Checkerboard) {
        int cx = x / scale;
        int cy = y / scale;
        tint = (((cx + cy) % 2) == 0) ? 1.0f : 0.65f;
    }
    else if (opts.pattern == PatternType::DiagonalStripes) {
        tint = ((((x + y) / scale) % 2) == 0) ? 1.0f : 0.6f;
    }
    else if (opts.pattern == PatternType::Dots) {
        int gx = x % scale;
        int gy = y % scale;
        int half = scale / 2;
        int dx = gx - half;
        int dy = gy - half;
        int rSq = (scale / 3) * (scale / 3);
        if (rSq < 1) rSq = 1;
        tint = ((dx * dx + dy * dy) <= rSq) ? 0.55f : 1.0f;
    }

    return Color4(
        clamp01(baseCol.R * tint),
        clamp01(baseCol.G * tint),
        clamp01(baseCol.B * tint),
        baseCol.A
    );
}

bool ColoringEngine::floodFillLayer(PaintLayer& layer,
    const unsigned char* compositedRgb,
    int width, int height,
    int screenClickX, int screenClickY,
    const Color4& fillColor,
    const FillOptions& options,
    std::vector<unsigned char>* outBeforeBuffer) const {
    if (!compositedRgb || width <= 0 || height <= 0) return false;

    layer.fillWidth = width;
    layer.fillHeight = height;
    size_t expectedBytes = static_cast<size_t>(width) * height * 4;
    if (layer.fillBuffer.size() != expectedBytes) {
        layer.fillBuffer.assign(expectedBytes, 0);
    }

    int px = screenClickX;
    int py = (height - 1) - screenClickY;
    if (px < 0 || px >= width || py < 0 || py >= height) return false;

    int startRgbIdx = (py * width + px) * 3;
    unsigned char targetR = compositedRgb[startRgbIdx];
    unsigned char targetG = compositedRgb[startRgbIdx + 1];
    unsigned char targetB = compositedRgb[startRgbIdx + 2];

    unsigned char baseR = toByte(fillColor.R);
    unsigned char baseG = toByte(fillColor.G);
    unsigned char baseB = toByte(fillColor.B);
    unsigned char baseA = toByte(fillColor.A);

    int tol = (options.tolerance < 0) ? 0 : options.tolerance;

    // Avoid redundant re-fill when target pixel already matches fill color within tolerance
    if (options.pattern == PatternType::None &&
        ColorManagementEngine::colorsMatchRgb(targetR, targetG, targetB, baseR, baseG, baseB, tol)) {
        return false;
    }

    if (outBeforeBuffer) {
        *outBeforeBuffer = layer.fillBuffer;
    }

    bool anyChanged = false;
    int maxSteps = (options.maxSteps > 0) ? options.maxSteps : 4000000;
    int steps = 0;

    if (options.contiguous) {
        std::vector<unsigned char> visited(static_cast<size_t>(width) * height, 0);
        std::queue<std::pair<int, int>> q;

        int startFlat = py * width + px;
        visited[startFlat] = 1;
        q.push(std::make_pair(px, py));

        const int dx4[4] = { 1, -1, 0, 0 };
        const int dy4[4] = { 0, 0, 1, -1 };
        const int dx8[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
        const int dy8[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };

        while (!q.empty() && steps < maxSteps) {
            std::pair<int, int> cur = q.front();
            q.pop();
            steps++;

            int cx = cur.first;
            int cy = cur.second;
            int outIdx = (cy * width + cx) * 4;

            if (!options.alphaLock || layer.fillBuffer[outIdx + 3] > 0) {
                Color4 pCol = applyPatternIfNeeded(fillColor, cx, cy, options);
                unsigned char pr = toByte(pCol.R);
                unsigned char pg = toByte(pCol.G);
                unsigned char pb = toByte(pCol.B);
                unsigned char pa = options.alphaLock ? layer.fillBuffer[outIdx + 3] : toByte(pCol.A);

                if (layer.fillBuffer[outIdx] != pr ||
                    layer.fillBuffer[outIdx + 1] != pg ||
                    layer.fillBuffer[outIdx + 2] != pb ||
                    layer.fillBuffer[outIdx + 3] != pa) {
                    layer.fillBuffer[outIdx] = pr;
                    layer.fillBuffer[outIdx + 1] = pg;
                    layer.fillBuffer[outIdx + 2] = pb;
                    layer.fillBuffer[outIdx + 3] = pa;
                    anyChanged = true;
                }
            }

            int dirs = options.eightConnected ? 8 : 4;
            const int* dxs = options.eightConnected ? dx8 : dx4;
            const int* dys = options.eightConnected ? dy8 : dy4;

            for (int d = 0; d < dirs; ++d) {
                int nx = cx + dxs[d];
                int ny = cy + dys[d];
                if (nx < 0 || nx >= width || ny < 0 || ny >= height) continue;

                int nFlat = ny * width + nx;
                if (visited[nFlat]) continue;

                int nRgbIdx = nFlat * 3;
                bool matches = ColorManagementEngine::colorsMatchRgb(
                    compositedRgb[nRgbIdx], compositedRgb[nRgbIdx + 1], compositedRgb[nRgbIdx + 2],
                    targetR, targetG, targetB, tol);

                // Anti-gap fill: allow crossing a single boundary pixel if both sides match target
                if (!matches && options.antiGapFill) {
                    int gapR = (options.antiGapRadius > 2) ? 2 : options.antiGapRadius;
                    int bx = cx + dxs[d] * (gapR + 1);
                    int by = cy + dys[d] * (gapR + 1);
                    if (bx >= 0 && bx < width && by >= 0 && by < height) {
                        int bRgbIdx = (by * width + bx) * 3;
                        if (ColorManagementEngine::colorsMatchRgb(
                            compositedRgb[bRgbIdx], compositedRgb[bRgbIdx + 1], compositedRgb[bRgbIdx + 2],
                            targetR, targetG, targetB, tol)) {
                            matches = true;
                        }
                    }
                }

                if (matches) {
                    visited[nFlat] = 1;
                    q.push(std::make_pair(nx, ny));
                }
            }
        }
    }
    else {
        int totalPixels = width * height;
        for (int flat = 0; flat < totalPixels && steps < maxSteps; ++flat) {
            steps++;
            int rgbIdx = flat * 3;
            if (ColorManagementEngine::colorsMatchRgb(
                compositedRgb[rgbIdx], compositedRgb[rgbIdx + 1], compositedRgb[rgbIdx + 2],
                targetR, targetG, targetB, tol)) {
                int cx = flat % width;
                int cy = flat / width;
                int outIdx = flat * 4;

                if (options.alphaLock && layer.fillBuffer[outIdx + 3] == 0) continue;

                Color4 pCol = applyPatternIfNeeded(fillColor, cx, cy, options);
                unsigned char pr = toByte(pCol.R);
                unsigned char pg = toByte(pCol.G);
                unsigned char pb = toByte(pCol.B);
                unsigned char pa = options.alphaLock ? layer.fillBuffer[outIdx + 3] : toByte(pCol.A);

                layer.fillBuffer[outIdx] = pr;
                layer.fillBuffer[outIdx + 1] = pg;
                layer.fillBuffer[outIdx + 2] = pb;
                layer.fillBuffer[outIdx + 3] = pa;
                anyChanged = true;
            }
        }
    }

    if (anyChanged) {
        layer.fillDirty = true;
    }
    return anyChanged;
}

bool ColoringEngine::solidFillLayer(PaintLayer& layer,
    const Color4& fillColor,
    bool alphaLock,
    std::vector<unsigned char>* outBeforeBuffer) const {
    if (layer.fillWidth <= 0 || layer.fillHeight <= 0 || layer.fillBuffer.empty()) {
        return false;
    }

    if (outBeforeBuffer) {
        *outBeforeBuffer = layer.fillBuffer;
    }

    unsigned char r = toByte(fillColor.R);
    unsigned char g = toByte(fillColor.G);
    unsigned char b = toByte(fillColor.B);
    unsigned char a = toByte(fillColor.A);

    for (size_t i = 0; i + 3 < layer.fillBuffer.size(); i += 4) {
        if (alphaLock && layer.fillBuffer[i + 3] == 0) continue;
        layer.fillBuffer[i] = r;
        layer.fillBuffer[i + 1] = g;
        layer.fillBuffer[i + 2] = b;
        layer.fillBuffer[i + 3] = alphaLock ? layer.fillBuffer[i + 3] : a;
    }

    layer.fillDirty = true;
    return true;
}

bool ColoringEngine::replaceColorInLayer(PaintLayer& layer,
    const Color4& oldColor,
    const Color4& newColor,
    int tolerance,
    bool alphaLock,
    std::vector<unsigned char>* outBeforeBuffer) const {
    if (layer.fillBuffer.empty()) return false;

    if (outBeforeBuffer) {
        *outBeforeBuffer = layer.fillBuffer;
    }

    unsigned char oldR = toByte(oldColor.R);
    unsigned char oldG = toByte(oldColor.G);
    unsigned char oldB = toByte(oldColor.B);

    unsigned char newR = toByte(newColor.R);
    unsigned char newG = toByte(newColor.G);
    unsigned char newB = toByte(newColor.B);
    unsigned char newA = toByte(newColor.A);

    bool changed = false;
    for (size_t i = 0; i + 3 < layer.fillBuffer.size(); i += 4) {
        if (layer.fillBuffer[i + 3] == 0) continue;
        if (alphaLock && layer.fillBuffer[i + 3] == 0) continue;

        if (ColorManagementEngine::colorsMatchRgb(
            layer.fillBuffer[i], layer.fillBuffer[i + 1], layer.fillBuffer[i + 2],
            oldR, oldG, oldB, tolerance)) {
            layer.fillBuffer[i] = newR;
            layer.fillBuffer[i + 1] = newG;
            layer.fillBuffer[i + 2] = newB;
            layer.fillBuffer[i + 3] = alphaLock ? layer.fillBuffer[i + 3] : newA;
            changed = true;
        }
    }

    if (changed) {
        layer.fillDirty = true;
    }
    return changed;
}

bool ColoringEngine::applyGradientToLayer(PaintLayer& layer,
    const GradientSettings& grad,
    bool alphaLock,
    std::vector<unsigned char>* outBeforeBuffer) const {
    if (layer.fillWidth <= 0 || layer.fillHeight <= 0 || layer.fillBuffer.empty()) {
        return false;
    }

    if (outBeforeBuffer) {
        *outBeforeBuffer = layer.fillBuffer;
    }

    int w = layer.fillWidth;
    int h = layer.fillHeight;

    float dx = grad.endX - grad.startX;
    float dy = grad.endY - grad.startY;
    float lenSq = dx * dx + dy * dy;
    if (lenSq < 1e-6f) lenSq = 1e-6f;

    for (int y = 0; y < h; ++y) {
        // Note: fillBuffer row 0 is bottom of OpenGL texture; map y to top-down [0..1]
        float ny = 1.0f - (static_cast<float>(y) / static_cast<float>(h > 1 ? h - 1 : 1));
        for (int x = 0; x < w; ++x) {
            float nx = static_cast<float>(x) / static_cast<float>(w > 1 ? w - 1 : 1);
            int idx = (y * w + x) * 4;

            if (alphaLock && layer.fillBuffer[idx + 3] == 0) continue;

            float t = 0.0f;
            float vx = nx - grad.startX;
            float vy = ny - grad.startY;

            if (grad.type == GradientType::Linear || grad.type == GradientType::MultiColor) {
                t = (vx * dx + vy * dy) / lenSq;
            }
            else if (grad.type == GradientType::Radial) {
                float dist = std::sqrt(vx * vx + vy * vy);
                float maxDist = std::sqrt(lenSq);
                t = dist / maxDist;
            }
            else if (grad.type == GradientType::Reflected) {
                float proj = (vx * dx + vy * dy) / lenSq;
                t = std::fabs(proj);
            }
            else if (grad.type == GradientType::Angular) {
                float angle = std::atan2(vy, vx); // [-pi, pi]
                t = (angle + kPi) / (2.0f * kPi);
            }

            Color4 c = sampleGradient(grad, t);
            layer.fillBuffer[idx] = toByte(c.R);
            layer.fillBuffer[idx + 1] = toByte(c.G);
            layer.fillBuffer[idx + 2] = toByte(c.B);
            layer.fillBuffer[idx + 3] = alphaLock ? layer.fillBuffer[idx + 3] : toByte(c.A);
        }
    }

    layer.fillDirty = true;
    return true;
}