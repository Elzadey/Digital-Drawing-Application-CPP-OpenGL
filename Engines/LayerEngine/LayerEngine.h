#pragma once

#include <string>
#include <vector>
#include "../../Vector3.h"
#include "../../Color4.h"

struct PaintLayer {
    std::string name;
    bool visible = true;
    float opacity = 1.0f;
    bool alphaLock = false;

    // CPU-side strokes / shapes on this layer
    std::vector<std::vector<Vector3>> strokes;

    // CPU-side RGBA pixel fill buffer (4 bytes per pixel)
    std::vector<unsigned char> fillBuffer;
    int fillWidth = 0;
    int fillHeight = 0;
    bool fillDirty = true;
};

class LayerEngine {
public:
    LayerEngine();

    int createLayer(const std::string& name = "");
    bool deleteLayer(int index);
    bool renameLayer(int index, const std::string& newName);

    int getLayerCount() const;
    int getActiveLayerIndex() const;
    bool setActiveLayerIndex(int index);

    PaintLayer* getLayer(int index);
    const PaintLayer* getLayer(int index) const;
    PaintLayer* getActiveLayer();
    const PaintLayer* getActiveLayer() const;

    bool setLayerVisible(int index, bool visible);
    bool setLayerOpacity(int index, float opacity);
    bool setLayerAlphaLock(int index, bool alphaLock);

    bool moveLayerUp(int index);
    bool moveLayerDown(int index);

    void ensureAllFillBuffers(int width, int height);
    void clearAllLayers();
    void clearLayer(int index);

private:
    static float clampOpacity(float v);

    std::vector<PaintLayer> layers_;
    int activeLayerIndex_;
    int nextLayerId_;
};