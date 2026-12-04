#include "LayerEngine.h"
#include <algorithm>

LayerEngine::LayerEngine()
    : activeLayerIndex_(0), nextLayerId_(1) {
    createLayer("Layer 1");
}

float LayerEngine::clampOpacity(float v) {
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

int LayerEngine::createLayer(const std::string& name) {
    PaintLayer layer;
    if (name.empty()) {
        layer.name = "Layer " + std::to_string(nextLayerId_);
    }
    else {
        layer.name = name;
    }
    nextLayerId_++;

    layer.visible = true;
    layer.opacity = 1.0f;
    layer.alphaLock = false;
    layer.fillWidth = 0;
    layer.fillHeight = 0;
    layer.fillDirty = true;

    if (!layers_.empty() && layers_[0].fillWidth > 0 && layers_[0].fillHeight > 0) {
        layer.fillWidth = layers_[0].fillWidth;
        layer.fillHeight = layers_[0].fillHeight;
        layer.fillBuffer.assign(static_cast<size_t>(layer.fillWidth) * layer.fillHeight * 4, 0);
    }

    layers_.push_back(layer);
    activeLayerIndex_ = static_cast<int>(layers_.size()) - 1;
    return activeLayerIndex_;
}

bool LayerEngine::deleteLayer(int index) {
    if (layers_.size() <= 1) return false;
    if (index < 0 || index >= static_cast<int>(layers_.size())) return false;

    layers_.erase(layers_.begin() + index);

    if (activeLayerIndex_ >= static_cast<int>(layers_.size())) {
        activeLayerIndex_ = static_cast<int>(layers_.size()) - 1;
    }
    else if (activeLayerIndex_ > index) {
        activeLayerIndex_--;
    }
    if (activeLayerIndex_ < 0) activeLayerIndex_ = 0;
    return true;
}

bool LayerEngine::renameLayer(int index, const std::string& newName) {
    if (index < 0 || index >= static_cast<int>(layers_.size())) return false;
    if (newName.empty()) return false;
    layers_[index].name = newName;
    return true;
}

int LayerEngine::getLayerCount() const {
    return static_cast<int>(layers_.size());
}

int LayerEngine::getActiveLayerIndex() const {
    return activeLayerIndex_;
}

bool LayerEngine::setActiveLayerIndex(int index) {
    if (index < 0 || index >= static_cast<int>(layers_.size())) return false;
    activeLayerIndex_ = index;
    return true;
}

PaintLayer* LayerEngine::getLayer(int index) {
    if (index < 0 || index >= static_cast<int>(layers_.size())) return nullptr;
    return &layers_[index];
}

const PaintLayer* LayerEngine::getLayer(int index) const {
    if (index < 0 || index >= static_cast<int>(layers_.size())) return nullptr;
    return &layers_[index];
}

PaintLayer* LayerEngine::getActiveLayer() {
    return getLayer(activeLayerIndex_);
}

const PaintLayer* LayerEngine::getActiveLayer() const {
    return getLayer(activeLayerIndex_);
}

bool LayerEngine::setLayerVisible(int index, bool visible) {
    if (index < 0 || index >= static_cast<int>(layers_.size())) return false;
    layers_[index].visible = visible;
    return true;
}

bool LayerEngine::setLayerOpacity(int index, float opacity) {
    if (index < 0 || index >= static_cast<int>(layers_.size())) return false;
    layers_[index].opacity = clampOpacity(opacity);
    return true;
}

bool LayerEngine::setLayerAlphaLock(int index, bool alphaLock) {
    if (index < 0 || index >= static_cast<int>(layers_.size())) return false;
    layers_[index].alphaLock = alphaLock;
    return true;
}

bool LayerEngine::moveLayerUp(int index) {
    if (index < 0 || index + 1 >= static_cast<int>(layers_.size())) return false;
    std::swap(layers_[index], layers_[index + 1]);
    if (activeLayerIndex_ == index) {
        activeLayerIndex_ = index + 1;
    }
    else if (activeLayerIndex_ == index + 1) {
        activeLayerIndex_ = index;
    }
    return true;
}

bool LayerEngine::moveLayerDown(int index) {
    if (index <= 0 || index >= static_cast<int>(layers_.size())) return false;
    std::swap(layers_[index], layers_[index - 1]);
    if (activeLayerIndex_ == index) {
        activeLayerIndex_ = index - 1;
    }
    else if (activeLayerIndex_ == index - 1) {
        activeLayerIndex_ = index;
    }
    return true;
}

void LayerEngine::ensureAllFillBuffers(int width, int height) {
    if (width <= 0 || height <= 0) return;

    const size_t expectedSize =
        static_cast<size_t>(width) *
        static_cast<size_t>(height) * 4;

    for (size_t i = 0; i < layers_.size(); ++i) {
        PaintLayer& layer = layers_[i];

        if (layer.fillWidth != width ||
            layer.fillHeight != height ||
            layer.fillBuffer.size() != expectedSize) {

            layer.fillWidth = width;
            layer.fillHeight = height;

            layer.fillBuffer.assign(expectedSize, 0);
            layer.fillDirty = true;
        }
    }
}

void LayerEngine::clearLayer(int index) {
    if (index < 0 || index >= static_cast<int>(layers_.size())) return;
    PaintLayer& layer = layers_[index];
    layer.strokes.clear();
    if (!layer.fillBuffer.empty()) {
        std::fill(layer.fillBuffer.begin(), layer.fillBuffer.end(), 0);
        layer.fillDirty = true;
    }
}

void LayerEngine::clearAllLayers() {
    for (size_t i = 0; i < layers_.size(); ++i) {
        clearLayer(static_cast<int>(i));
    }
}