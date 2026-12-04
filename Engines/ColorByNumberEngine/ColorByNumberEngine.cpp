#include "ColorByNumberEngine.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#endif
#include "../../stb_image/stb_image.h"
#include <cmath>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <queue>
#include <set>

namespace {
    template <typename T>
    T clampVal(T v, T lo, T hi) {
        if (v < lo) return lo;
        if (v > hi) return hi;
        return v;
    }

    std::string toLowerAscii(const std::string& s) {
        std::string out = s;
        for (size_t i = 0; i < out.size(); ++i) {
            if (out[i] >= 'A' && out[i] <= 'Z') {
                out[i] = static_cast<char>(out[i] - 'A' + 'a');
            }
        }
        return out;
    }

    bool hasSupportedImageExtension(const std::string& fileName) {
        std::string low = toLowerAscii(fileName);
        auto endsWith = [&](const std::string& ext) {
            return low.size() >= ext.size() &&
                   low.compare(low.size() - ext.size(), ext.size(), ext) == 0;
        };
        return endsWith(".png") || endsWith(".jpg") || endsWith(".jpeg") || endsWith(".bmp");
    }

    std::string makeCacheKey(const std::string& path) {
        unsigned long long h = 14695981039346656037ULL;
        for (unsigned char c : path) {
            h ^= static_cast<unsigned long long>(c);
            h *= 1099511628211ULL;
        }
        std::ostringstream oss;
        oss << std::hex << h;
        return oss.str();
    }

    std::string prettifyName(const std::string& fileName) {
        size_t dot = fileName.find_last_of('.');
        std::string stem = (dot == std::string::npos) ? fileName : fileName.substr(0, dot);
        for (char& ch : stem) {
            if (ch == '_' || ch == '-') ch = ' ';
        }
        return stem;
    }
}

ColorByNumberEngine::ColorByNumberEngine()
    : templateIndex_(0),
      selectedColorIndex_(1) {
    scanExternalGallery("Color_by_Number");
    if (!scannedAssets_.empty()) {
        std::string diag;
        if (!loadImageTemplate(scannedAssets_[0].filePath,
                               scannedAssets_[0].category,
                               scannedAssets_[0].subcategory,
                               &diag)) {
            loadTemplate(0);
        }
    }
    else {
        loadTemplate(0);
    }
}

void ColorByNumberEngine::scanExternalGallery(const std::string& rootFolder) {
    scannedAssets_.clear();
    CreateDirectoryA("Color_by_Number_Cache", nullptr);
    scanDirectoryRecursive(rootFolder, "", "");
}

void ColorByNumberEngine::scanDirectoryRecursive(const std::string& currentDir,
                                                 const std::string& category,
                                                 const std::string& subcategory) {
    std::string pattern = currentDir + "\\*";
    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA(pattern.c_str(), &findData);
    if (hFind == INVALID_HANDLE_VALUE) return;

    do {
        std::string name = findData.cFileName;
        if (name == "." || name == "..") continue;
        std::string fullPath = currentDir + "\\" + name;

        if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            std::string nextCat = category.empty() ? name : category;
            std::string nextSub = category.empty() ? "" : (subcategory.empty() ? name : (subcategory + "/" + name));
            scanDirectoryRecursive(fullPath, nextCat, nextSub);
        }
        else {
            if (hasSupportedImageExtension(name)) {
                CbnAssetEntry entry;
                entry.title = prettifyName(name);
                entry.category = category.empty() ? "General" : category;
                entry.subcategory = subcategory.empty() ? "General" : subcategory;
                entry.filePath = fullPath;
                scannedAssets_.push_back(entry);
            }
        }
    } while (FindNextFileA(hFind, &findData));

    FindClose(hFind);
}

std::vector<std::string> ColorByNumberEngine::getCategories() const {
    std::set<std::string> uniq;
    for (size_t i = 0; i < scannedAssets_.size(); ++i) {
        uniq.insert(scannedAssets_[i].category);
    }
    return std::vector<std::string>(uniq.begin(), uniq.end());
}

std::vector<std::string> ColorByNumberEngine::getSubcategories(const std::string& category) const {
    std::set<std::string> uniq;
    for (size_t i = 0; i < scannedAssets_.size(); ++i) {
        if (category.empty() || scannedAssets_[i].category == category) {
            uniq.insert(scannedAssets_[i].subcategory);
        }
    }
    return std::vector<std::string>(uniq.begin(), uniq.end());
}

std::vector<int> ColorByNumberEngine::getAssetIndicesFor(const std::string& category,
                                                         const std::string& subcategory) const {
    std::vector<int> indices;
    for (size_t i = 0; i < scannedAssets_.size(); ++i) {
        bool catOk = category.empty() || scannedAssets_[i].category == category;
        bool subOk = subcategory.empty() || subcategory == "All" || scannedAssets_[i].subcategory == subcategory;
        if (catOk && subOk) {
            indices.push_back(static_cast<int>(i));
        }
    }
    return indices;
}

bool ColorByNumberEngine::loadImageTemplate(const std::string& imagePath,
                                            const std::string& category,
                                            const std::string& subcategory,
                                            std::string* outWarning) {
    int origW = 0, origH = 0, channels = 0;
    unsigned char* raw = stbi_load(imagePath.c_str(), &origW, &origH, &channels, 4);
    if (!raw || origW <= 0 || origH <= 0) {
        lastDiagnostic_ = "Failed to read image: " + imagePath;
        if (outWarning) *outWarning = lastDiagnostic_;
        if (raw) stbi_image_free(raw);
        return false;
    }

    if (origW < 32 || origH < 32) {
        lastDiagnostic_ = "Image resolution is too low.";
        if (outWarning) *outWarning = lastDiagnostic_;
        stbi_image_free(raw);
        return false;
    }

    workW_ = origW;
    workH_ = origH;
    sourceRgba_.assign(raw, raw + static_cast<size_t>(origW) * origH * 4);
    stbi_image_free(raw);

    // Black ink wall mask so flood fill never leaks outside black outlines
    wallMask_.assign(static_cast<size_t>(workW_) * workH_, 0);
    for (int y = 0; y < workH_; ++y) {
        for (int x = 0; x < workW_; ++x) {
            size_t idx = (static_cast<size_t>(y) * workW_ + x) * 4;
            float r = sourceRgba_[idx] / 255.0f;
            float g = sourceRgba_[idx + 1] / 255.0f;
            float b = sourceRgba_[idx + 2] / 255.0f;
            float a = sourceRgba_[idx + 3] / 255.0f;

            r = r * a + (1.0f - a);
            g = g * a + (1.0f - a);
            b = b * a + (1.0f - a);

            float lum = 0.299f * r + 0.587f * g + 0.114f * b;
            if (lum < 0.45f) {
                wallMask_[static_cast<size_t>(y) * workW_ + x] = 1;
            }
        }
    }

    template_.name = prettifyName(imagePath.substr(imagePath.find_last_of("/\\") + 1));
    template_.category = category;
    template_.subcategory = subcategory;
    template_.sourcePath = imagePath;
    template_.imageWidth = origW;
    template_.imageHeight = origH;

    float aspect = static_cast<float>(origW) / static_cast<float>(origH);
    float maxHalfW = 0.72f;
    float maxHalfH = 0.86f;
    float halfW = maxHalfW;
    float halfH = maxHalfH;
    if (aspect > (maxHalfW / maxHalfH)) {
        halfH = halfW / aspect;
    }
    else {
        halfW = halfH * aspect;
    }

    float cx = -0.36f;
    float cy = -0.02f;
    template_.quadLeft = cx - halfW;
    template_.quadRight = cx + halfW;
    template_.quadTop = cy + halfH;
    template_.quadBottom = cy - halfH;

    template_.palette = {
        Color4(0.95f, 0.52f, 0.16f, 1.0f),
        Color4(0.96f, 0.78f, 0.22f, 1.0f),
        Color4(0.24f, 0.68f, 0.42f, 1.0f),
        Color4(0.22f, 0.58f, 0.88f, 1.0f),
        Color4(0.66f, 0.40f, 0.86f, 1.0f),
        Color4(0.88f, 0.28f, 0.34f, 1.0f)
    };
    template_.colorNames = {
        "Slot 1",
        "Slot 2",
        "Slot 3",
        "Slot 4",
        "Slot 5",
        "Slot 6"
    };

    std::vector<int> visited(static_cast<size_t>(workW_) * workH_, 0);
    struct RegionCandidate {
        int pxX, pxY;
        int area;
        float minX, maxX, top, bottom;
    };
    std::vector<RegionCandidate> found;

    const int dx[4] = { 1, -1, 0, 0 };
    const int dy[4] = { 0, 0, 1, -1 };

    for (int y = 1; y < workH_ - 1; ++y) {
        for (int x = 1; x < workW_ - 1; ++x) {
            size_t start = static_cast<size_t>(y) * workW_ + x;
            if (wallMask_[start] != 0 || visited[start] != 0) continue;

            std::queue<std::pair<int, int>> q;
            q.push({ x, y });
            visited[start] = 1;

            int area = 0;
            long long sumX = 0, sumY = 0;
            int minPxX = x, maxPxX = x, minPxY = y, maxPxY = y;
            bool touchesBorder = false;

            while (!q.empty()) {
                auto cur = q.front();
                q.pop();
                int cxp = cur.first;
                int cyp = cur.second;
                if (cxp <= 0 || cxp >= workW_ - 1 || cyp <= 0 || cyp >= workH_ - 1) {
                    touchesBorder = true;
                }

                ++area;
                sumX += cxp;
                sumY += cyp;
                minPxX = (std::min)(minPxX, cxp);
                maxPxX = (std::max)(maxPxX, cxp);
                minPxY = (std::min)(minPxY, cyp);
                maxPxY = (std::max)(maxPxY, cyp);

                for (int d = 0; d < 4; ++d) {
                    int nx = cxp + dx[d];
                    int ny = cyp + dy[d];
                    if (nx < 0 || nx >= workW_ || ny < 0 || ny >= workH_) continue;
                    size_t nIdx = static_cast<size_t>(ny) * workW_ + nx;
                    if (wallMask_[nIdx] == 0 && visited[nIdx] == 0) {
                        visited[nIdx] = 1;
                        q.push({ nx, ny });
                    }
                }
            }

            int totalPx = workW_ * workH_;
            if (!touchesBorder && area >= 25 && area < (totalPx * 45) / 100) {
                int avgX = static_cast<int>(sumX / area);
                int avgY = static_cast<int>(sumY / area);

                float u0 = static_cast<float>(minPxX) / static_cast<float>(workW_);
                float u1 = static_cast<float>(maxPxX) / static_cast<float>(workW_);
                float v0 = 1.0f - (static_cast<float>(maxPxY) / static_cast<float>(workH_));
                float v1 = 1.0f - (static_cast<float>(minPxY) / static_cast<float>(workH_));

                RegionCandidate rc;
                rc.pxX = avgX;
                rc.pxY = avgY;
                rc.area = area;
                rc.minX = template_.quadLeft + u0 * (template_.quadRight - template_.quadLeft);
                rc.maxX = template_.quadLeft + u1 * (template_.quadRight - template_.quadLeft);
                rc.bottom = template_.quadBottom + v0 * (template_.quadTop - template_.quadBottom);
                rc.top = template_.quadBottom + v1 * (template_.quadTop - template_.quadBottom);
                found.push_back(rc);
            }
        }
    }

    std::sort(found.begin(), found.end(), [](const RegionCandidate& a, const RegionCandidate& b) {
        return a.area > b.area;
    });
    if (found.size() > 60) {
        found.resize(60);
    }

    template_.regions.clear();
    int palCount = static_cast<int>(template_.palette.size());
    for (size_t i = 0; i < found.size(); ++i) {
        const RegionCandidate& rc = found[i];
        CbnRegion reg;
        reg.id = static_cast<int>(i) + 1;
        reg.colorIndex = static_cast<int>(i % palCount) + 1;
        reg.seedPxX = rc.pxX;
        reg.seedPxY = rc.pxY;
        reg.fillSeedX = rc.pxX;
        reg.fillSeedY = rc.pxY;
        reg.filledColor = template_.palette[reg.colorIndex - 1];
        reg.filled = false;

        float u = (static_cast<float>(rc.pxX) + 0.5f) / static_cast<float>(workW_);
        float v = 1.0f - ((static_cast<float>(rc.pxY) + 0.5f) / static_cast<float>(workH_));
        reg.labelX = template_.quadLeft + u * (template_.quadRight - template_.quadLeft);
        reg.labelY = template_.quadBottom + v * (template_.quadTop - template_.quadBottom);

        reg.polyX = { rc.minX, rc.maxX, rc.maxX, rc.minX };
        reg.polyY = { rc.top, rc.top, rc.bottom, rc.bottom };
        template_.regions.push_back(reg);
    }

    selectedColorIndex_ = 1;
    loadCacheProgress(imagePath);
    saveCacheMetadata(imagePath);
    rebuildRenderedRgbaFromRegions();

    lastDiagnostic_ = "Loaded " + template_.name + " (" + std::to_string(template_.regions.size()) + " areas)";
    if (outWarning) *outWarning = "";
    return true;
}

void ColorByNumberEngine::saveCacheMetadata(const std::string& sourcePath) const {
    CreateDirectoryA("Color_by_Number_Cache", nullptr);
    std::string cacheFile = "Color_by_Number_Cache\\" + makeCacheKey(sourcePath) + ".cbn";
    std::ofstream ofs(cacheFile.c_str(), std::ios::out | std::ios::trunc);
    if (!ofs.is_open()) return;

    ofs << "regions=" << template_.regions.size() << "\n";
    ofs << "filled_mask=";
    for (size_t i = 0; i < template_.regions.size(); ++i) {
        ofs << (template_.regions[i].filled ? '1' : '0');
    }
    ofs << "\n";
}

bool ColorByNumberEngine::loadCacheProgress(const std::string& sourcePath) {
    std::string cacheFile = "Color_by_Number_Cache\\" + makeCacheKey(sourcePath) + ".cbn";
    std::ifstream ifs(cacheFile.c_str());
    if (!ifs.is_open()) return false;

    std::string line;
    while (std::getline(ifs, line)) {
        const std::string prefix = "filled_mask=";
        if (line.compare(0, prefix.size(), prefix) == 0) {
            std::string mask = line.substr(prefix.size());
            if (mask.size() != template_.regions.size()) return false;
            for (size_t i = 0; i < template_.regions.size(); ++i) {
                template_.regions[i].filled = (mask[i] == '1');
                if (template_.regions[i].filled &&
                    template_.regions[i].colorIndex >= 1 &&
                    template_.regions[i].colorIndex <= static_cast<int>(template_.palette.size())) {
                    template_.regions[i].filledColor = template_.palette[template_.regions[i].colorIndex - 1];
                }
            }
            return true;
        }
    }
    return false;
}

void ColorByNumberEngine::loadTemplate(int templateIndex) {
    if (!scannedAssets_.empty()) {
        int idx = templateIndex;
        if (idx < 0) idx = 0;
        idx = idx % static_cast<int>(scannedAssets_.size());
        templateIndex_ = idx;
        std::string diag;
        if (loadImageTemplate(scannedAssets_[idx].filePath,
                              scannedAssets_[idx].category,
                              scannedAssets_[idx].subcategory,
                              &diag)) {
            return;
        }
    }

    templateIndex_ = (templateIndex < 0) ? 0 : (templateIndex % 3);
    selectedColorIndex_ = 1;
    if (templateIndex_ == 0) buildCozyPorchTemplate();
    else if (templateIndex_ == 1) buildSpaceRocketTemplate();
    else buildGardenButterflyTemplate();
}

void ColorByNumberEngine::setSelectedColorIndex(int idx) {
    int maxIdx = static_cast<int>(template_.palette.size());
    if (maxIdx <= 0) {
        selectedColorIndex_ = 1;
        return;
    }
    if (idx < 1) idx = 1;
    if (idx > maxIdx) idx = maxIdx;
    selectedColorIndex_ = idx;
}

void ColorByNumberEngine::setPaletteColor(int colorIndex1Based, const Color4& col) {
    if (colorIndex1Based < 1 || colorIndex1Based > static_cast<int>(template_.palette.size())) return;
    template_.palette[colorIndex1Based - 1] = col;
    // Do NOT overwrite already-filled regions so changing the picker color only affects new fills
}

void ColorByNumberEngine::floodFillComponent(int startX, int startY, const Color4& fillCol) {
    if (workW_ <= 0 || workH_ <= 0 || renderedRgba_.size() != static_cast<size_t>(workW_) * workH_ * 4) return;
    if (startX < 0 || startX >= workW_ || startY < 0 || startY >= workH_) return;
    if (wallMask_[static_cast<size_t>(startY) * workW_ + startX] != 0) return;

    uint8_t r8 = static_cast<uint8_t>(clampVal(fillCol.R, 0.0f, 1.0f) * 255.0f);
    uint8_t g8 = static_cast<uint8_t>(clampVal(fillCol.G, 0.0f, 1.0f) * 255.0f);
    uint8_t b8 = static_cast<uint8_t>(clampVal(fillCol.B, 0.0f, 1.0f) * 255.0f);

    std::vector<uint8_t> seen(static_cast<size_t>(workW_) * workH_, 0);
    std::queue<std::pair<int, int>> q;
    q.push({ startX, startY });
    seen[static_cast<size_t>(startY) * workW_ + startX] = 1;

    const int dx[4] = { 1, -1, 0, 0 };
    const int dy[4] = { 0, 0, 1, -1 };

    while (!q.empty()) {
        auto cur = q.front();
        q.pop();
        int cx = cur.first;
        int cy = cur.second;

        size_t pIdx = (static_cast<size_t>(cy) * workW_ + cx) * 4;
        if (!wallMask_[static_cast<size_t>(cy) * workW_ + cx]) {
            renderedRgba_[pIdx + 0] = r8;
            renderedRgba_[pIdx + 1] = g8;
            renderedRgba_[pIdx + 2] = b8;
            renderedRgba_[pIdx + 3] = 255;
        }

        for (int d = 0; d < 4; ++d) {
            int nx = cx + dx[d];
            int ny = cy + dy[d];
            if (nx < 0 || nx >= workW_ || ny < 0 || ny >= workH_) continue;
            size_t nCell = static_cast<size_t>(ny) * workW_ + nx;
            if (wallMask_[nCell] == 0 && seen[nCell] == 0) {
                seen[nCell] = 1;
                q.push({ nx, ny });
            }
        }
    }
}

void ColorByNumberEngine::rebuildRenderedRgbaFromRegions() {
    if (workW_ <= 0 || workH_ <= 0 || sourceRgba_.empty()) return;
    renderedRgba_ = sourceRgba_;

    for (size_t i = 0; i < template_.regions.size(); ++i) {
        const CbnRegion& reg = template_.regions[i];
        if (!reg.filled) continue;
        int sx = (reg.fillSeedX >= 0) ? reg.fillSeedX : reg.seedPxX;
        int sy = (reg.fillSeedY >= 0) ? reg.fillSeedY : reg.seedPxY;
        floodFillComponent(sx, sy, reg.filledColor);
    }

    renderedRgbaDirty_ = true;
}

bool ColorByNumberEngine::tryFillAt(float ndcX, float ndcY, bool /*requireMatchingColor*/) {
    if (workW_ <= 0 || workH_ <= 0) return false;
    float wSpan = template_.quadRight - template_.quadLeft;
    float hSpan = template_.quadTop - template_.quadBottom;
    if (wSpan <= 1e-6f || hSpan <= 1e-6f) return false;

    float u = (ndcX - template_.quadLeft) / wSpan;
    float v = (ndcY - template_.quadBottom) / hSpan;
    if (u < 0.0f || u > 1.0f || v < 0.0f || v > 1.0f) return false;

    int pxX = clampVal(static_cast<int>(u * workW_), 0, workW_ - 1);
    int pxY = clampVal(static_cast<int>((1.0f - v) * workH_), 0, workH_ - 1);

    // Strictly stop on black line walls; never color outside or over black lines
    if (wallMask_[static_cast<size_t>(pxY) * workW_ + pxX] != 0) {
        return false;
    }

    Color4 chosenCol = Color4(0.95f, 0.52f, 0.16f, 1.0f);
    if (selectedColorIndex_ >= 1 && selectedColorIndex_ <= static_cast<int>(template_.palette.size())) {
        chosenCol = template_.palette[selectedColorIndex_ - 1];
    }

    int bestIdx = -1;
    float bestDist2 = 1e18f;
    for (size_t i = 0; i < template_.regions.size(); ++i) {
        const CbnRegion& reg = template_.regions[i];
        float dxp = static_cast<float>(reg.seedPxX - pxX);
        float dyp = static_cast<float>(reg.seedPxY - pxY);
        float d2 = dxp * dxp + dyp * dyp;
        if (d2 < bestDist2) {
            bestDist2 = d2;
            bestIdx = static_cast<int>(i);
        }
    }
    if (bestIdx >= 0) {
        template_.regions[bestIdx].filled = true;
        template_.regions[bestIdx].colorIndex = selectedColorIndex_;
        template_.regions[bestIdx].fillSeedX = pxX;
        template_.regions[bestIdx].fillSeedY = pxY;
        template_.regions[bestIdx].filledColor = chosenCol;
    }

    if (renderedRgba_.size() != static_cast<size_t>(workW_) * workH_ * 4 && !sourceRgba_.empty()) {
        renderedRgba_ = sourceRgba_;
    }

    floodFillComponent(pxX, pxY, chosenCol);
    renderedRgbaDirty_ = true;

    if (!template_.sourcePath.empty()) {
        saveCacheMetadata(template_.sourcePath);
    }
    return true;
}

void ColorByNumberEngine::resetProgress() {
    for (size_t i = 0; i < template_.regions.size(); ++i) {
        template_.regions[i].filled = false;
        template_.regions[i].fillSeedX = template_.regions[i].seedPxX;
        template_.regions[i].fillSeedY = template_.regions[i].seedPxY;
    }
    if (!template_.sourcePath.empty()) {
        saveCacheMetadata(template_.sourcePath);
    }
    rebuildRenderedRgbaFromRegions();
}

ColorByNumberAnimationState ColorByNumberEngine::captureAnimationState() const {
    ColorByNumberAnimationState state;
    state.sourcePath = template_.sourcePath;
    state.palette = template_.palette;
    state.selectedColorIndex = selectedColorIndex_;
    state.filledRegions.reserve(template_.regions.size());
    state.regionColorIndices.reserve(template_.regions.size());
    state.fillSeedX.reserve(template_.regions.size());
    state.fillSeedY.reserve(template_.regions.size());
    state.filledColors.reserve(template_.regions.size());
    for (size_t i = 0; i < template_.regions.size(); ++i) {
        state.filledRegions.push_back(template_.regions[i].filled);
        state.regionColorIndices.push_back(template_.regions[i].colorIndex);
        state.fillSeedX.push_back(template_.regions[i].fillSeedX);
        state.fillSeedY.push_back(template_.regions[i].fillSeedY);
        state.filledColors.push_back(template_.regions[i].filledColor);
    }
    return state;
}

bool ColorByNumberEngine::restoreAnimationState(const ColorByNumberAnimationState& state) {
    if (state.sourcePath != template_.sourcePath ||
        state.filledRegions.size() != template_.regions.size() ||
        state.palette.size() != template_.palette.size()) {
        return false;
    }

    template_.palette = state.palette;
    selectedColorIndex_ = state.selectedColorIndex;
    for (size_t i = 0; i < template_.regions.size(); ++i) {
        template_.regions[i].filled = state.filledRegions[i];
        if (i < state.regionColorIndices.size()) {
            template_.regions[i].colorIndex = state.regionColorIndices[i];
        }
        if (i < state.fillSeedX.size()) {
            template_.regions[i].fillSeedX = state.fillSeedX[i];
        }
        if (i < state.fillSeedY.size()) {
            template_.regions[i].fillSeedY = state.fillSeedY[i];
        }
        if (i < state.filledColors.size()) {
            template_.regions[i].filledColor = state.filledColors[i];
        }
    }
    rebuildRenderedRgbaFromRegions();
    return true;
}

int ColorByNumberEngine::getFilledCount() const {
    int count = 0;
    for (size_t i = 0; i < template_.regions.size(); ++i) {
        if (template_.regions[i].filled) ++count;
    }
    return count;
}

int ColorByNumberEngine::getTotalCount() const {
    return static_cast<int>(template_.regions.size());
}

float ColorByNumberEngine::getCompletionPercent() const {
    int total = getTotalCount();
    if (total <= 0) return 0.0f;
    return (static_cast<float>(getFilledCount()) / static_cast<float>(total)) * 100.0f;
}

bool ColorByNumberEngine::isColorCompleted(int colorIndex) const {
    if (colorIndex <= 0) return false;
    int totalForColor = 0;
    int filledForColor = 0;
    for (size_t i = 0; i < template_.regions.size(); ++i) {
        if (template_.regions[i].colorIndex == colorIndex) {
            ++totalForColor;
            if (template_.regions[i].filled) ++filledForColor;
        }
    }
    return (totalForColor > 0 && filledForColor >= totalForColor);
}

void ColorByNumberEngine::buildCozyPorchTemplate() {
    template_.name = "Cozy Porch & Garden";
    template_.palette = { Color4(0.95f, 0.52f, 0.16f, 1.0f), Color4(0.22f, 0.58f, 0.88f, 1.0f) };
    template_.colorNames = { "Slot 1", "Slot 2" };
    template_.regions.clear();
}

void ColorByNumberEngine::buildSpaceRocketTemplate() {
    template_.name = "Space Rocket Adventure";
    template_.palette = { Color4(0.95f, 0.52f, 0.16f, 1.0f), Color4(0.22f, 0.58f, 0.88f, 1.0f) };
    template_.colorNames = { "Slot 1", "Slot 2" };
    template_.regions.clear();
}

void ColorByNumberEngine::buildGardenButterflyTemplate() {
    template_.name = "Garden Butterfly";
    template_.palette = { Color4(0.66f, 0.40f, 0.86f, 1.0f), Color4(0.96f, 0.78f, 0.22f, 1.0f) };
    template_.colorNames = { "Slot 1", "Slot 2" };
    template_.regions.clear();
}
