#pragma once

#include "AnimationEngine.h"

namespace animation {

class AnimationPanel {
public:
    AnimationPanel();

    // Returns true when the active frame's artwork state was changed or switched.
    bool render(AnimationEngine& animation, LayerEngine& liveDrawingState);
    bool render(AnimationEngine& animation, ColorByNumberEngine& coloringEngine);
    bool consumeGifExportRequest();

private:
    bool renderImpl(AnimationEngine& animation,
                    LayerEngine* liveDrawingState,
                    ColorByNumberEngine* coloringEngine);
    bool showFpsError_;
    bool gifExportRequested_;
};

} // namespace animation
