#include "HistoryEngine.h"

HistoryEngine::HistoryEngine(size_t maxEntries)
    : maxEntries_(maxEntries > 0 ? maxEntries : 1) {
}

void HistoryEngine::setMaxEntries(size_t maxEntries) {
    maxEntries_ = (maxEntries > 0) ? maxEntries : 1;
    trimUndoHistory();
}

size_t HistoryEngine::getMaxEntries() const {
    return maxEntries_;
}

void HistoryEngine::trimUndoHistory() {
    while (undoStack_.size() > maxEntries_) {
        undoStack_.erase(undoStack_.begin());
    }
}

void HistoryEngine::recordCommand(const HistoryCommand& cmd) {
    undoStack_.push_back(cmd);
    redoStack_.clear();
    trimUndoHistory();
}

void HistoryEngine::clear() {
    undoStack_.clear();
    redoStack_.clear();
}

bool HistoryEngine::canUndo() const {
    return !undoStack_.empty();
}

bool HistoryEngine::canRedo() const {
    return !redoStack_.empty();
}

size_t HistoryEngine::undoCount() const {
    return undoStack_.size();
}

size_t HistoryEngine::redoCount() const {
    return redoStack_.size();
}

bool HistoryEngine::undo(IHistoryTarget& target) {
    if (undoStack_.empty()) return false;

    HistoryCommand cmd = undoStack_.back();
    undoStack_.pop_back();
    redoStack_.push_back(cmd);

    if (cmd.type == HistoryActionType::StrokeAdd) {
        std::vector<Vector3> emptyPts;
        target.applyStrokeState(cmd.layerIndex, cmd.strokeIndex, emptyPts, true);
    }
    else if (cmd.type == HistoryActionType::StrokeModify) {
        target.applyStrokeState(cmd.layerIndex, cmd.strokeIndex, cmd.beforeStroke, false);
    }
    else if (cmd.type == HistoryActionType::FillChange) {
        target.applyFillState(cmd.layerIndex, cmd.fillWidth, cmd.fillHeight,
            cmd.fillPatches, cmd.useSparseFillPatch, false,
            cmd.beforeFillSnapshot);
    }
    else if (cmd.type == HistoryActionType::LayerStateChange && cmd.hasLayerProps) {
        target.applyLayerPropsState(cmd.layerIndex, cmd.beforeLayerName, cmd.beforeVisible,
            cmd.beforeOpacity, cmd.beforeAlphaLock);
    }

    return true;
}

bool HistoryEngine::redo(IHistoryTarget& target) {
    if (redoStack_.empty()) return false;

    HistoryCommand cmd = redoStack_.back();
    redoStack_.pop_back();
    undoStack_.push_back(cmd);

    if (cmd.type == HistoryActionType::StrokeAdd) {
        target.applyStrokeState(cmd.layerIndex, cmd.strokeIndex, cmd.afterStroke, false);
    }
    else if (cmd.type == HistoryActionType::StrokeModify) {
        target.applyStrokeState(cmd.layerIndex, cmd.strokeIndex, cmd.afterStroke, false);
    }
    else if (cmd.type == HistoryActionType::FillChange) {
        target.applyFillState(cmd.layerIndex, cmd.fillWidth, cmd.fillHeight,
            cmd.fillPatches, cmd.useSparseFillPatch, true,
            cmd.afterFillSnapshot);
    }
    else if (cmd.type == HistoryActionType::LayerStateChange && cmd.hasLayerProps) {
        target.applyLayerPropsState(cmd.layerIndex, cmd.afterLayerName, cmd.afterVisible,
            cmd.afterOpacity, cmd.afterAlphaLock);
    }

    return true;
}