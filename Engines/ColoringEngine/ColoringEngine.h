#pragma once

#include <vector>
#include "../../Color4.h"
#include "../LayerEngine/LayerEngine.h"

enum class GradientType {
    Linear,
    Radial,
    Angular,
    Reflected,
    MultiColor
};

enum class PatternType {
    None,
    Checkerboard,
    DiagonalStripes,
    Dots
};

struct GradientStop {
    float position = 0.0f; // [0..1]
    Color4 color = Color4(0.0f, 0.0f, 0.0f, 1.0f);
};

struct GradientSettings {
    GradientType type = GradientType::Linear;
    float startX = 0.2f; // normalized [0..1] across canvas
    float startY = 0.5f;
    float endX = 0.8f;
    float endY = 0.5f;
    std::vector<GradientStop> stops;
};

struct FillOptions {
    int tolerance = 0;         // [0..255]
    bool contiguous = true;      // true = connected region, false = global matching pixels
    bool eightConnected = false; // 4-connected vs 8-connected neighbors
    bool antiGapFill = false;    // bridges tiny 1px boundary gaps if enabled
    int antiGapRadius = 1;       // [1..2]
    bool alphaLock = false;      // only color pixels that already have non-zero alpha
    int maxSteps = 4000000;      // safety cap against runaway traversal
    PatternType pattern = PatternType::None;
    int patternScale = 8;
};

class ColoringEngine {
public:
    ColoringEngine();

    bool floodFillLayer(PaintLayer& layer,
        const unsigned char* compositedRgb,
        int width, int height,
        int screenClickX, int screenClickY,
        const Color4& fillColor,
        const FillOptions& options,
        std::vector<unsigned char>* outBeforeBuffer = nullptr) const;

    bool solidFillLayer(PaintLayer& layer,
        const Color4& fillColor,
        bool alphaLock = false,
        std::vector<unsigned char>* outBeforeBuffer = nullptr) const;

    bool replaceColorInLayer(PaintLayer& layer,
        const Color4& oldColor,
        const Color4& newColor,
        int tolerance,
        bool alphaLock = false,
        std::vector<unsigned char>* outBeforeBuffer = nullptr) const;

    bool applyGradientToLayer(PaintLayer& layer,
        const GradientSettings& grad,
        bool alphaLock = false,
        std::vector<unsigned char>* outBeforeBuffer = nullptr) const;

private:
    static unsigned char toByte(float v);
    static float clamp01(float v);
    static Color4 sampleGradient(const GradientSettings& grad, float t);
    static Color4 applyPatternIfNeeded(const Color4& baseCol, int x, int y, const FillOptions& opts);
};