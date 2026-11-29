#pragma once

#include <vector>
#include "../../Vector3.h"
#include "../../Color4.h"

enum class BrushType {
    Pencil,
    HardBrush,
    SoftBrush,
    Airbrush,
    Marker,
    CalligraphyBrush,
    PixelBrush,
    Eraser
};

struct BrushSettings {
    BrushType type = BrushType::Pencil;
    float size = 3.0f;
    float opacity = 1.0f;
    float hardness = 1.0f;
    float spacing = 0.15f;
    float flow = 1.0f;
    float smoothing = 0.35f;
};

class BrushEngine {
public:
    BrushEngine();

    void setSettings(const BrushSettings& settings);
    const BrushSettings& getSettings() const;

    void setBrushType(BrushType type);
    BrushType getBrushType() const;

    void setSize(float size);
    float getSize() const;

    void setOpacity(float opacity);
    float getOpacity() const;

    void setHardness(float hardness);
    float getHardness() const;

    void setSpacing(float spacing);
    float getSpacing() const;

    void setFlow(float flow);
    float getFlow() const;

    void setSmoothing(float smoothing);
    float getSmoothing() const;

    // Computes effective color & point thickness for a stroke sample
    Color4 computeSampleColor(const Color4& baseColor, const Color4& backgroundColor, int sampleIndex) const;
    float computeSampleThickness(float dx, float dy) const;

    // Applies stroke smoothing in NDC space
    std::vector<Vector3> smoothStroke(const std::vector<Vector3>& rawPoints) const;

private:
    static float clamp01(float v);
    BrushSettings settings_;
};