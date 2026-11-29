#include "BrushEngine.h"
#include <cmath>

BrushEngine::BrushEngine() {
}

float BrushEngine::clamp01(float v) {
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

void BrushEngine::setSettings(const BrushSettings& settings) {
    settings_ = settings;
    settings_.opacity = clamp01(settings_.opacity);
    settings_.hardness = clamp01(settings_.hardness);
    settings_.flow = clamp01(settings_.flow);
    settings_.smoothing = clamp01(settings_.smoothing);
    if (settings_.spacing < 0.02f) settings_.spacing = 0.02f;
    if (settings_.spacing > 2.0f) settings_.spacing = 2.0f;
    if (settings_.size < 1.0f) settings_.size = 1.0f;
}

const BrushSettings& BrushEngine::getSettings() const {
    return settings_;
}

void BrushEngine::setBrushType(BrushType type) {
    settings_.type = type;
    if (type == BrushType::Pencil || type == BrushType::PixelBrush) {
        settings_.hardness = 1.0f;
        settings_.opacity = 1.0f;
        settings_.flow = 1.0f;
    }
    else if (type == BrushType::HardBrush) {
        settings_.hardness = 0.9f;
        settings_.opacity = 1.0f;
        settings_.flow = 0.95f;
    }
    else if (type == BrushType::SoftBrush) {
        settings_.hardness = 0.25f;
        settings_.opacity = 0.75f;
        settings_.flow = 0.65f;
    }
    else if (type == BrushType::Airbrush) {
        settings_.hardness = 0.1f;
        settings_.opacity = 0.35f;
        settings_.flow = 0.35f;
    }
    else if (type == BrushType::Marker) {
        settings_.hardness = 0.75f;
        settings_.opacity = 0.55f;
        settings_.flow = 0.7f;
    }
    else if (type == BrushType::CalligraphyBrush) {
        settings_.hardness = 0.85f;
        settings_.opacity = 0.9f;
        settings_.flow = 0.85f;
    }
    else if (type == BrushType::Eraser) {
        settings_.hardness = 1.0f;
        settings_.opacity = 1.0f;
        settings_.flow = 1.0f;
    }
}

BrushType BrushEngine::getBrushType() const {
    return settings_.type;
}

void BrushEngine::setSize(float size) {
    settings_.size = (size < 1.0f) ? 1.0f : size;
}

float BrushEngine::getSize() const {
    return settings_.size;
}

void BrushEngine::setOpacity(float opacity) {
    settings_.opacity = clamp01(opacity);
}

float BrushEngine::getOpacity() const {
    return settings_.opacity;
}

void BrushEngine::setHardness(float hardness) {
    settings_.hardness = clamp01(hardness);
}

float BrushEngine::getHardness() const {
    return settings_.hardness;
}

void BrushEngine::setSpacing(float spacing) {
    if (spacing < 0.02f) spacing = 0.02f;
    if (spacing > 2.0f) spacing = 2.0f;
    settings_.spacing = spacing;
}

float BrushEngine::getSpacing() const {
    return settings_.spacing;
}

void BrushEngine::setFlow(float flow) {
    settings_.flow = clamp01(flow);
}

float BrushEngine::getFlow() const {
    return settings_.flow;
}

void BrushEngine::setSmoothing(float smoothing) {
    settings_.smoothing = clamp01(smoothing);
}

float BrushEngine::getSmoothing() const {
    return settings_.smoothing;
}

Color4 BrushEngine::computeSampleColor(const Color4& baseColor, const Color4& backgroundColor, int sampleIndex) const {
    if (settings_.type == BrushType::Eraser) {
        return Color4(backgroundColor.R, backgroundColor.G, backgroundColor.B, 1.0f);
    }

    float effectiveAlpha = baseColor.A * settings_.opacity * settings_.flow;
    if (settings_.type == BrushType::Airbrush) {
        float pulse = 0.65f + 0.35f * std::sin(static_cast<float>(sampleIndex) * 1.7f);
        effectiveAlpha *= pulse;
    }
    effectiveAlpha = clamp01(effectiveAlpha);
    return Color4(baseColor.R, baseColor.G, baseColor.B, effectiveAlpha);
}

float BrushEngine::computeSampleThickness(float dx, float dy) const {
    float baseSize = settings_.size;
    if (settings_.type == BrushType::PixelBrush) {
        float snapped = std::floor(baseSize + 0.5f);
        return (snapped < 1.0f) ? 1.0f : snapped;
    }
    if (settings_.type == BrushType::CalligraphyBrush) {
        float speed = std::sqrt(dx * dx + dy * dy);
        float factor = 1.35f - (speed * 4.0f);
        if (factor < 0.45f) factor = 0.45f;
        if (factor > 1.6f) factor = 1.6f;
        return baseSize * factor;
    }
    if (settings_.type == BrushType::Airbrush) {
        return baseSize * (1.1f + 0.3f * (1.0f - settings_.hardness));
    }
    return baseSize;
}

std::vector<Vector3> BrushEngine::smoothStroke(const std::vector<Vector3>& rawPoints) const {
    if (rawPoints.size() < 3 || settings_.smoothing <= 0.001f) {
        return rawPoints;
    }

    std::vector<Vector3> result = rawPoints;
    float alpha = 1.0f - (settings_.smoothing * 0.75f);
    if (alpha < 0.15f) alpha = 0.15f;

    for (size_t i = 1; i < result.size(); ++i) {
        result[i].x = result[i - 1].x + alpha * (result[i].x - result[i - 1].x);
        result[i].y = result[i - 1].y + alpha * (result[i].y - result[i - 1].y);
    }
    return result;
}