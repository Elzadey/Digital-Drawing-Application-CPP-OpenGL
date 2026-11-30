#pragma once

#include <chrono>
#include <cstddef>
#include <vector>

#include "AnimationFrame.h"
#include "../Engines/ColorByNumberEngine/ColorByNumberEngine.h"

namespace animation {

class AnimationEngine {
public:
    static const int DefaultFramesPerSecond = 12;
    static const int MinimumFramesPerSecond = 1;
    static const int MaximumFramesPerSecond = 60;

    AnimationEngine();

    std::size_t getFrameCount() const;
    int getSelectedFrameIndex() const;
    const AnimationFrame* getFrame(std::size_t index) const;
    void activateTimeline(LayerEngine& drawingState);
    void activateTimeline(ColorByNumberEngine& coloringEngine);

    bool addFrame(const LayerEngine& drawingState);
    bool addFrame(ColorByNumberEngine& coloringEngine);
    bool deleteSelectedFrame(LayerEngine& liveDrawingState);
    bool deleteSelectedFrame(ColorByNumberEngine& coloringEngine);
    bool duplicateSelectedFrame(LayerEngine& liveDrawingState);
    bool duplicateSelectedFrame(ColorByNumberEngine& coloringEngine);
    bool selectFrame(std::size_t index, LayerEngine& liveDrawingState);
    bool selectFrame(std::size_t index, ColorByNumberEngine& coloringEngine);
    void captureCurrentFrame(const LayerEngine& liveDrawingState);
    void captureCurrentFrame(ColorByNumberEngine& coloringEngine);
    void resetColoringTimeline(ColorByNumberEngine& coloringEngine);

    bool play(LayerEngine& liveDrawingState);
    bool play(ColorByNumberEngine& coloringEngine);
    bool pause();
    bool stop(LayerEngine& liveDrawingState);
    bool stop(ColorByNumberEngine& coloringEngine);
    bool update(LayerEngine& liveDrawingState);
    bool update(ColorByNumberEngine& coloringEngine);
    void deferPlaybackUpdate();
    bool isPlaying() const;
    bool isPaused() const;

    bool setFramesPerSecond(int framesPerSecond);
    int getFramesPerSecond() const;

    void setLooping(bool looping);
    bool isLooping() const;

private:
    typedef std::chrono::steady_clock Clock;
    enum class TimelineType {
        Drawing,
        Coloring
    };

    void restoreSelectedFrame(LayerEngine& liveDrawingState);
    bool restoreSelectedFrame(ColorByNumberEngine& coloringEngine);
    void activateTimeline(TimelineType timeline);
    int getActiveSelectedFrameIndex() const;
    std::size_t getActiveFrameCount() const;
    void resetPlaybackClock();

    std::vector<AnimationFrame> frames_;
    int selectedFrameIndex_;
    std::vector<ColorByNumberAnimationState> coloringFrames_;
    int selectedColoringFrameIndex_;
    TimelineType activeTimeline_;
    int framesPerSecond_;
    bool looping_;
    bool playing_;
    bool paused_;
    Clock::time_point lastUpdate_;
    std::chrono::duration<double> accumulatedTime_;
};

} // namespace animation
