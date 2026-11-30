#pragma once

#include "../Engines/LayerEngine/LayerEngine.h"

namespace animation {

class AnimationFrame {
public:
    AnimationFrame();
    explicit AnimationFrame(const LayerEngine& drawingState);

    const LayerEngine& getDrawingState() const;
    void setDrawingState(const LayerEngine& drawingState);

private:
    LayerEngine drawingState_;
};

} // namespace animation
