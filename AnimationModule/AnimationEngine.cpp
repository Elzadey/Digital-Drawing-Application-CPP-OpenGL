#include "AnimationEngine.h"

#include <cmath>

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

AnimationEngine::AnimationEngine()
    : selectedFrameIndex_(-1),
      selectedColoringFrameIndex_(-1),
      activeTimeline_(TimelineType::Drawing),
      framesPerSecond_(DefaultFramesPerSecond),
      looping_(true),
      playing_(false),
      paused_(false),
      lastUpdate_(Clock::now()),
      accumulatedTime_(0.0) {
}

std::size_t AnimationEngine::getFrameCount() const {
    return getActiveFrameCount();
}

int AnimationEngine::getSelectedFrameIndex() const {
    return getActiveSelectedFrameIndex();
}

const AnimationFrame* AnimationEngine::getFrame(std::size_t index) const {
    return activeTimeline_ == TimelineType::Drawing && index < frames_.size()
        ? &frames_[index]
        : nullptr;
}

void AnimationEngine::activateTimeline(LayerEngine&) {
    activateTimeline(TimelineType::Drawing);
}

void AnimationEngine::activateTimeline(ColorByNumberEngine&) {
    activateTimeline(TimelineType::Coloring);
}

void AnimationEngine::activateTimeline(TimelineType timeline) {
    if (activeTimeline_ == timeline) return;
    playing_ = false;
    paused_ = false;
    accumulatedTime_ = std::chrono::duration<double>(0.0);
    activeTimeline_ = timeline;
}

int AnimationEngine::getActiveSelectedFrameIndex() const {
    return activeTimeline_ == TimelineType::Drawing
        ? selectedFrameIndex_
        : selectedColoringFrameIndex_;
}

std::size_t AnimationEngine::getActiveFrameCount() const {
    return activeTimeline_ == TimelineType::Drawing
        ? frames_.size()
        : coloringFrames_.size();
}

bool AnimationEngine::addFrame(const LayerEngine& drawingState) {
    activateTimeline(TimelineType::Drawing);
    captureCurrentFrame(drawingState);
    playing_ = false;
    paused_ = false;
    accumulatedTime_ = std::chrono::duration<double>(0.0);

    AnimationFrame newFrame(drawingState);
    std::vector<AnimationFrame>::iterator insertionPoint = frames_.end();
    if (selectedFrameIndex_ >= 0 &&
        selectedFrameIndex_ < static_cast<int>(frames_.size())) {
        insertionPoint = frames_.begin() + selectedFrameIndex_ + 1;
    }

    const std::vector<AnimationFrame>::iterator insertedFrame =
        frames_.insert(insertionPoint, newFrame);
    const std::size_t newIndex = static_cast<std::size_t>(
        insertedFrame - frames_.begin());
    selectedFrameIndex_ = static_cast<int>(newIndex);
    return true;
}

bool AnimationEngine::addFrame(ColorByNumberEngine& coloringEngine) {
    activateTimeline(TimelineType::Coloring);
    captureCurrentFrame(coloringEngine);
    playing_ = false;
    paused_ = false;
    accumulatedTime_ = std::chrono::duration<double>(0.0);
    std::ptrdiff_t offset = static_cast<std::ptrdiff_t>(selectedColoringFrameIndex_) + 1;
    if (offset < 0) offset = 0;
    if (offset > static_cast<std::ptrdiff_t>(coloringFrames_.size())) {
        offset = static_cast<std::ptrdiff_t>(coloringFrames_.size());
    }
    coloringFrames_.insert(coloringFrames_.begin() + offset,
                            coloringEngine.captureAnimationState());
    ++selectedColoringFrameIndex_;
    return true;
}

bool AnimationEngine::deleteSelectedFrame(LayerEngine& liveDrawingState) {
    activateTimeline(TimelineType::Drawing);
    if (selectedFrameIndex_ < 0 ||
        selectedFrameIndex_ >= static_cast<int>(frames_.size())) {
        return false;
    }

    captureCurrentFrame(liveDrawingState);
    playing_ = false;
    paused_ = false;
    accumulatedTime_ = std::chrono::duration<double>(0.0);
    frames_.erase(frames_.begin() + selectedFrameIndex_);

    if (frames_.empty()) {
        selectedFrameIndex_ = -1;
        return true;
    }

    if (selectedFrameIndex_ >= static_cast<int>(frames_.size())) {
        selectedFrameIndex_ = static_cast<int>(frames_.size()) - 1;
    }
    restoreSelectedFrame(liveDrawingState);
    return true;
}

bool AnimationEngine::deleteSelectedFrame(ColorByNumberEngine& coloringEngine) {
    activateTimeline(TimelineType::Coloring);
    if (selectedColoringFrameIndex_ < 0 ||
        selectedColoringFrameIndex_ >= static_cast<int>(coloringFrames_.size())) {
        return false;
    }

    captureCurrentFrame(coloringEngine);
    playing_ = false;
    paused_ = false;
    accumulatedTime_ = std::chrono::duration<double>(0.0);
    coloringFrames_.erase(coloringFrames_.begin() + selectedColoringFrameIndex_);
    if (coloringFrames_.empty()) {
        selectedColoringFrameIndex_ = -1;
        return true;
    }
    if (selectedColoringFrameIndex_ >= static_cast<int>(coloringFrames_.size())) {
        selectedColoringFrameIndex_ = static_cast<int>(coloringFrames_.size()) - 1;
    }
    return restoreSelectedFrame(coloringEngine);
}

bool AnimationEngine::duplicateSelectedFrame(LayerEngine& liveDrawingState) {
    activateTimeline(TimelineType::Drawing);
    if (selectedFrameIndex_ < 0 ||
        selectedFrameIndex_ >= static_cast<int>(frames_.size())) {
        return false;
    }

    captureCurrentFrame(liveDrawingState);
    playing_ = false;
    paused_ = false;
    accumulatedTime_ = std::chrono::duration<double>(0.0);

    const std::size_t sourceIndex = static_cast<std::size_t>(selectedFrameIndex_);
    AnimationFrame duplicate(frames_[sourceIndex].getDrawingState());
    frames_.insert(frames_.begin() + selectedFrameIndex_ + 1, duplicate);
    ++selectedFrameIndex_;
    restoreSelectedFrame(liveDrawingState);
    return true;
}

bool AnimationEngine::duplicateSelectedFrame(ColorByNumberEngine& coloringEngine) {
    activateTimeline(TimelineType::Coloring);
    if (selectedColoringFrameIndex_ < 0 ||
        selectedColoringFrameIndex_ >= static_cast<int>(coloringFrames_.size())) {
        return false;
    }
    captureCurrentFrame(coloringEngine);
    playing_ = false;
    paused_ = false;
    accumulatedTime_ = std::chrono::duration<double>(0.0);
    const ColorByNumberAnimationState duplicate =
        coloringFrames_[static_cast<std::size_t>(selectedColoringFrameIndex_)];
    coloringFrames_.insert(coloringFrames_.begin() + selectedColoringFrameIndex_ + 1,
                            duplicate);
    ++selectedColoringFrameIndex_;
    return restoreSelectedFrame(coloringEngine);
}

bool AnimationEngine::selectFrame(std::size_t index, LayerEngine& liveDrawingState) {
    activateTimeline(TimelineType::Drawing);
    if (index >= frames_.size()) {
        return false;
    }

    if (selectedFrameIndex_ >= 0 &&
        selectedFrameIndex_ < static_cast<int>(frames_.size())) {
        captureCurrentFrame(liveDrawingState);
    }

    playing_ = false;
    paused_ = false;
    accumulatedTime_ = std::chrono::duration<double>(0.0);
    if (selectedFrameIndex_ == static_cast<int>(index)) {
        return true;
    }

    selectedFrameIndex_ = static_cast<int>(index);
    restoreSelectedFrame(liveDrawingState);
    return true;
}

bool AnimationEngine::selectFrame(std::size_t index, ColorByNumberEngine& coloringEngine) {
    activateTimeline(TimelineType::Coloring);
    if (index >= coloringFrames_.size()) return false;
    captureCurrentFrame(coloringEngine);
    playing_ = false;
    paused_ = false;
    accumulatedTime_ = std::chrono::duration<double>(0.0);
    if (selectedColoringFrameIndex_ == static_cast<int>(index)) return true;
    selectedColoringFrameIndex_ = static_cast<int>(index);
    return restoreSelectedFrame(coloringEngine);
}

void AnimationEngine::captureCurrentFrame(const LayerEngine& liveDrawingState) {
    activateTimeline(TimelineType::Drawing);
    if (selectedFrameIndex_ < 0 ||
        selectedFrameIndex_ >= static_cast<int>(frames_.size())) {
        return;
    }
    frames_[static_cast<std::size_t>(selectedFrameIndex_)].setDrawingState(liveDrawingState);
}

void AnimationEngine::captureCurrentFrame(ColorByNumberEngine& coloringEngine) {
    activateTimeline(TimelineType::Coloring);
    if (selectedColoringFrameIndex_ < 0 ||
        selectedColoringFrameIndex_ >= static_cast<int>(coloringFrames_.size())) {
        return;
    }
    coloringFrames_[static_cast<std::size_t>(selectedColoringFrameIndex_)] =
        coloringEngine.captureAnimationState();
}

void AnimationEngine::resetColoringTimeline(ColorByNumberEngine& coloringEngine) {
    activateTimeline(TimelineType::Coloring);
    coloringFrames_.clear();
    selectedColoringFrameIndex_ = -1;
    playing_ = false;
    paused_ = false;
    accumulatedTime_ = std::chrono::duration<double>(0.0);
    addFrame(coloringEngine);
}

bool AnimationEngine::play(LayerEngine& liveDrawingState) {
    activateTimeline(TimelineType::Drawing);
    if (frames_.empty()) {
        return false;
    }
    if (playing_) {
        return true;
    }

    captureCurrentFrame(liveDrawingState);
    const int previousIndex = selectedFrameIndex_;
    if (!paused_ && !looping_ &&
        selectedFrameIndex_ >= static_cast<int>(frames_.size()) - 1) {
        selectedFrameIndex_ = 0;
    }
    if (selectedFrameIndex_ != previousIndex) {
        restoreSelectedFrame(liveDrawingState);
    }
    playing_ = true;
    paused_ = false;
    accumulatedTime_ = std::chrono::duration<double>(0.0);
    resetPlaybackClock();
    return true;
}

bool AnimationEngine::play(ColorByNumberEngine& coloringEngine) {
    activateTimeline(TimelineType::Coloring);
    if (coloringFrames_.empty()) return false;
    if (playing_) return true;
    captureCurrentFrame(coloringEngine);
    if (!paused_ && !looping_ &&
        selectedColoringFrameIndex_ >= static_cast<int>(coloringFrames_.size()) - 1) {
        selectedColoringFrameIndex_ = 0;
        restoreSelectedFrame(coloringEngine);
    }
    playing_ = true;
    paused_ = false;
    accumulatedTime_ = std::chrono::duration<double>(0.0);
    resetPlaybackClock();
    return true;
}

bool AnimationEngine::pause() {
    if (!playing_) {
        return false;
    }
    playing_ = false;
    paused_ = true;
    accumulatedTime_ = std::chrono::duration<double>(0.0);
    return true;
}

bool AnimationEngine::stop(LayerEngine& liveDrawingState) {
    activateTimeline(TimelineType::Drawing);
    const bool frameChanged = !frames_.empty() && selectedFrameIndex_ != 0;
    captureCurrentFrame(liveDrawingState);
    playing_ = false;
    paused_ = false;
    accumulatedTime_ = std::chrono::duration<double>(0.0);

    if (!frames_.empty()) {
        selectedFrameIndex_ = 0;
        restoreSelectedFrame(liveDrawingState);
    }
    else {
        selectedFrameIndex_ = -1;
    }
    return frameChanged;
}

bool AnimationEngine::stop(ColorByNumberEngine& coloringEngine) {
    activateTimeline(TimelineType::Coloring);
    const bool frameChanged = !coloringFrames_.empty() && selectedColoringFrameIndex_ != 0;
    captureCurrentFrame(coloringEngine);
    playing_ = false;
    paused_ = false;
    accumulatedTime_ = std::chrono::duration<double>(0.0);
    if (!coloringFrames_.empty()) {
        selectedColoringFrameIndex_ = 0;
        restoreSelectedFrame(coloringEngine);
    }
    else {
        selectedColoringFrameIndex_ = -1;
    }
    return frameChanged;
}

bool AnimationEngine::update(LayerEngine& liveDrawingState) {
    activateTimeline(TimelineType::Drawing);
    if (!playing_ || frames_.empty() ||
        selectedFrameIndex_ < 0 ||
        selectedFrameIndex_ >= static_cast<int>(frames_.size())) {
        return false;
    }

    const Clock::time_point now = Clock::now();
    accumulatedTime_ += now - lastUpdate_;
    lastUpdate_ = now;

    const double frameDuration = 1.0 / static_cast<double>(framesPerSecond_);
    const double accumulatedSeconds = accumulatedTime_.count();
    const double framesDue = std::floor(accumulatedSeconds / frameDuration);
    if (framesDue < 1.0) {
        return false;
    }

    accumulatedTime_ = std::chrono::duration<double>(
        std::fmod(accumulatedSeconds, frameDuration));

    const std::size_t frameCount = frames_.size();
    const std::size_t currentIndex = static_cast<std::size_t>(selectedFrameIndex_);
    std::size_t nextIndex = currentIndex;

    if (looping_) {
        const double wrappedSteps = std::fmod(framesDue, static_cast<double>(frameCount));
        nextIndex = (currentIndex + static_cast<std::size_t>(wrappedSteps)) % frameCount;
    }
    else {
        const std::size_t stepsUntilEnd = frameCount - 1 - currentIndex;
        if (framesDue >= static_cast<double>(stepsUntilEnd)) {
            nextIndex = frameCount - 1;
            playing_ = false;
            paused_ = false;
            accumulatedTime_ = std::chrono::duration<double>(0.0);
        }
        else {
            nextIndex += static_cast<std::size_t>(framesDue);
        }
    }

    if (nextIndex == currentIndex) {
        return false;
    }
    selectedFrameIndex_ = static_cast<int>(nextIndex);
    restoreSelectedFrame(liveDrawingState);
    return true;
}

bool AnimationEngine::update(ColorByNumberEngine& coloringEngine) {
    activateTimeline(TimelineType::Coloring);
    if (!playing_ || coloringFrames_.empty() ||
        selectedColoringFrameIndex_ < 0 ||
        selectedColoringFrameIndex_ >= static_cast<int>(coloringFrames_.size())) {
        return false;
    }

    const Clock::time_point now = Clock::now();
    accumulatedTime_ += now - lastUpdate_;
    lastUpdate_ = now;
    const double frameDuration = 1.0 / static_cast<double>(framesPerSecond_);
    const double accumulatedSeconds = accumulatedTime_.count();
    const double framesDue = std::floor(accumulatedSeconds / frameDuration);
    if (framesDue < 1.0) return false;

    accumulatedTime_ = std::chrono::duration<double>(
        std::fmod(accumulatedSeconds, frameDuration));
    const std::size_t frameCount = coloringFrames_.size();
    const std::size_t currentIndex = static_cast<std::size_t>(selectedColoringFrameIndex_);
    std::size_t nextIndex = currentIndex;
    if (looping_) {
        const double wrappedSteps = std::fmod(framesDue, static_cast<double>(frameCount));
        nextIndex = (currentIndex + static_cast<std::size_t>(wrappedSteps)) % frameCount;
    }
    else {
        const std::size_t stepsUntilEnd = frameCount - 1 - currentIndex;
        if (framesDue >= static_cast<double>(stepsUntilEnd)) {
            nextIndex = frameCount - 1;
            playing_ = false;
            paused_ = false;
            accumulatedTime_ = std::chrono::duration<double>(0.0);
        }
        else {
            nextIndex += static_cast<std::size_t>(framesDue);
        }
    }
    if (nextIndex == currentIndex) return false;
    selectedColoringFrameIndex_ = static_cast<int>(nextIndex);
    return restoreSelectedFrame(coloringEngine);
}

void AnimationEngine::deferPlaybackUpdate() {
    if (!playing_) return;
    accumulatedTime_ = std::chrono::duration<double>(0.0);
    resetPlaybackClock();
}

bool AnimationEngine::isPlaying() const {
    return playing_;
}

bool AnimationEngine::isPaused() const {
    return paused_;
}

bool AnimationEngine::setFramesPerSecond(int framesPerSecond) {
    if (framesPerSecond < MinimumFramesPerSecond ||
        framesPerSecond > MaximumFramesPerSecond) {
        return false;
    }
    framesPerSecond_ = framesPerSecond;
    return true;
}

int AnimationEngine::getFramesPerSecond() const {
    return framesPerSecond_;
}

void AnimationEngine::setLooping(bool looping) {
    looping_ = looping;
}

bool AnimationEngine::isLooping() const {
    return looping_;
}

void AnimationEngine::restoreSelectedFrame(LayerEngine& liveDrawingState) {
    if (selectedFrameIndex_ < 0 ||
        selectedFrameIndex_ >= static_cast<int>(frames_.size())) {
        return;
    }
    liveDrawingState = frames_[static_cast<std::size_t>(selectedFrameIndex_)].getDrawingState();
    markFillBuffersDirty(liveDrawingState);
}

bool AnimationEngine::restoreSelectedFrame(ColorByNumberEngine& coloringEngine) {
    if (selectedColoringFrameIndex_ < 0 ||
        selectedColoringFrameIndex_ >= static_cast<int>(coloringFrames_.size())) {
        return false;
    }
    return coloringEngine.restoreAnimationState(
        coloringFrames_[static_cast<std::size_t>(selectedColoringFrameIndex_)]);
}

void AnimationEngine::resetPlaybackClock() {
    lastUpdate_ = Clock::now();
}

} // namespace animation
