#pragma once

#include <vector>
#include <string>
#include <cstdint>
#include "../../Color4.h"

struct CbnRegion {
    int id = 0;
    int colorIndex = 1; // 1-based index into palette
    std::vector<float> polyX;
    std::vector<float> polyY;
    float labelX = 0.0f;
    float labelY = 0.0f;
    int seedPxX = 0;
    int seedPxY = 0;
    int fillSeedX = -1;
    int fillSeedY = -1;
    Color4 filledColor = Color4(0.95f, 0.52f, 0.16f, 1.0f);
    bool filled = false;
};

struct CbnTemplate {
    std::string name;
    std::string category;
    std::string subcategory;
    std::string sourcePath;
    int imageWidth = 0;
    int imageHeight = 0;
    float quadLeft = -0.92f;
    float quadRight = 0.18f;
    float quadTop = 0.76f;
    float quadBottom = -0.76f;
    std::vector<Color4> palette;
    std::vector<std::string> colorNames;
    std::vector<CbnRegion> regions;
};

struct CbnAssetEntry {
    std::string title;
    std::string category;
    std::string subcategory;
    std::string filePath;
};

struct ColorByNumberAnimationState {
    std::string sourcePath;
    std::vector<bool> filledRegions;
    std::vector<int> regionColorIndices;
    std::vector<int> fillSeedX;
    std::vector<int> fillSeedY;
    std::vector<Color4> filledColors;
    std::vector<Color4> palette;
    int selectedColorIndex = 1;
};

class ColorByNumberEngine {
public:
    ColorByNumberEngine();

    void scanExternalGallery(const std::string& rootFolder = "Color_by_Number");
    const std::vector<CbnAssetEntry>& getScannedAssets() const { return scannedAssets_; }
    std::vector<std::string> getCategories() const;
    std::vector<std::string> getSubcategories(const std::string& category) const;
    std::vector<int> getAssetIndicesFor(const std::string& category, const std::string& subcategory) const;

    bool loadImageTemplate(const std::string& imagePath,
                           const std::string& category = "",
                           const std::string& subcategory = "",
                           std::string* outWarning = nullptr);

    void loadTemplate(int templateIndex);
    int getTemplateIndex() const { return templateIndex_; }
    const CbnTemplate& getTemplate() const { return template_; }

    int getSelectedColorIndex() const { return selectedColorIndex_; }
    void setSelectedColorIndex(int idx);
    void setPaletteColor(int colorIndex1Based, const Color4& col);

    // Flood-fills strictly inside closed black-line boundaries at (ndcX, ndcY)
    bool tryFillAt(float ndcX, float ndcY, bool requireMatchingColor = false);
    void resetProgress();
    ColorByNumberAnimationState captureAnimationState() const;
    bool restoreAnimationState(const ColorByNumberAnimationState& state);

    int getFilledCount() const;
    int getTotalCount() const;
    float getCompletionPercent() const;
    bool isColorCompleted(int colorIndex) const;

    // RGBA buffer (size = imageWidth * imageHeight * 4) with filled regions painted solidly inside black outlines
    const std::vector<uint8_t>& getRenderedRgbaBuffer() const { return renderedRgba_; }
    bool isRenderedRgbaDirty() const { return renderedRgbaDirty_; }
    void clearRenderedRgbaDirty() const { renderedRgbaDirty_ = false; }

    const std::string& getLastDiagnostic() const { return lastDiagnostic_; }

private:
    void scanDirectoryRecursive(const std::string& currentDir,
                                const std::string& category,
                                const std::string& subcategory);
    void saveCacheMetadata(const std::string& sourcePath) const;
    bool loadCacheProgress(const std::string& sourcePath);

    void rebuildRenderedRgbaFromRegions();
    void floodFillComponent(int startX, int startY, const Color4& fillCol);

    void buildCozyPorchTemplate();
    void buildSpaceRocketTemplate();
    void buildGardenButterflyTemplate();

    int templateIndex_;
    int selectedColorIndex_;
    CbnTemplate template_;
    std::vector<CbnAssetEntry> scannedAssets_;
    std::string lastDiagnostic_;

    int workW_ = 0;
    int workH_ = 0;
    std::vector<uint8_t> sourceRgba_;
    std::vector<uint8_t> wallMask_; // 1 = black line boundary, 0 = fillable interior
    mutable std::vector<uint8_t> renderedRgba_;
    mutable bool renderedRgbaDirty_ = true;
};
