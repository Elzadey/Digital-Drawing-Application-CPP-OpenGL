#pragma once

#include <vector>
#include <string>
#include "../../Vector3.h"
#include "../../Color4.h"

enum class HistoryActionType {
    StrokeAdd,
    StrokeModify,
    FillChange,
    LayerStateChange
};

struct PixelPatch {
    int x;
    int y;
    unsigned char oldR, oldG, oldB, oldA;
    unsigned char newR, newG, newB, newA;
};

struct HistoryCommand {
    HistoryActionType type = HistoryActionType::StrokeAdd;
    int layerIndex = 0;
    int strokeIndex = -1;

    // For stroke add / modify / transform
    std::vector<Vector3> beforeStroke;
    std::vector<Vector3> afterStroke;

    // Sparse pixel changes (avoids full-canvas copy when change set is small)
    bool useSparseFillPatch = false;
    std::vector<PixelPatch> fillPatches;
    std::vector<unsigned char> beforeFillSnapshot;
    std::vector<unsigned char> afterFillSnapshot;
    int fillWidth = 0;
    int fillHeight = 0;

    // Optional layer properties snapshot
    bool hasLayerProps = false;
    std::string beforeLayerName;
    std::string afterLayerName;
    bool beforeVisible = true;
    bool afterVisible = true;
    float beforeOpacity = 1.0f;
    float afterOpacity = 1.0f;
    bool beforeAlphaLock = false;
    bool afterAlphaLock = false;
};

class IHistoryTarget {
public:
    virtual ~IHistoryTarget() = default;
    virtual void applyStrokeState(int layerIndex, int strokeIndex, const std::vector<Vector3>& vertices, bool removeStroke) = 0;
    virtual void applyFillState(int layerIndex, int width, int height,
        const std::vector<PixelPatch>& patches, bool usePatch, bool applyAfter,
        const std::vector<unsigned char>& snapshot) = 0;
    virtual void applyLayerPropsState(int layerIndex, const std::string& name, bool visible,
        float opacity, bool alphaLock) = 0;
};

class HistoryEngine {
public:
    explicit HistoryEngine(size_t maxEntries = 100);

    void setMaxEntries(size_t maxEntries);
    size_t getMaxEntries() const;

    void recordCommand(const HistoryCommand& cmd);
    void clear();

    bool canUndo() const;
    bool canRedo() const;
    size_t undoCount() const;
    size_t redoCount() const;

    bool undo(IHistoryTarget& target);
    bool redo(IHistoryTarget& target);

private:
    void trimUndoHistory();

    size_t maxEntries_;
    std::vector<HistoryCommand> undoStack_;
    std::vector<HistoryCommand> redoStack_;
};