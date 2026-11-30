#include "AnimationFrame.h"

namespace animation {

namespace {
    void markFillBuffersDirty(LayerEngine& drawingState) {
        for (int i = 0; i < drawingState.getLayerCount(); ++i) {
            PaintLayer* layer = drawingState.getLayer(i);
            if (layer) {
                layer->fillDirty = true;
            }
        }
    }
}

AnimationFrame::AnimationFrame()
    : drawingState_() {
}

AnimationFrame::AnimationFrame(const LayerEngine& drawingState)
    : drawingState_(drawingState) {
    markFillBuffersDirty(drawingState_);
}

const LayerEngine& AnimationFrame::getDrawingState() const {
    return drawingState_;
}

void AnimationFrame::setDrawingState(const LayerEngine& drawingState) {
    drawingState_ = drawingState;
    markFillBuffersDirty(drawingState_);
}

} // namespace animation
