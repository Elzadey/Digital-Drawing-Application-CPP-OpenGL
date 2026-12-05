#pragma once

#include <string>
#include <unordered_map>
#include <Imgui/imgui.h>

namespace ui {

// Loads image files as small OpenGL textures (lazily, one per frame) so the
// real pictures can be shown in the UI.
class ThumbCache {
public:
    static ThumbCache& get();

    // Call once per frame before drawing (resets the per-frame load budget).
    void beginFrame();

    // Draws the picture into [a, b]. Returns false while it is not ready yet
    // (or if it failed to load), so the caller can draw a placeholder.
    bool draw(ImDrawList* dl, const std::string& path, ImVec2 a, ImVec2 b, float rounding, bool cover);

private:
    struct Entry {
        unsigned int tex = 0;
        int w = 0;
        int h = 0;
        bool failed = false;
    };
    bool load(const std::string& path, Entry& out);

    std::unordered_map<std::string, Entry> map_;
    int budget_ = 1;
};

// Polaroid card: white sticker card, picture with ink border, pin on top,
// name underneath, slightly tilted.
struct TileOptions {
    bool cover = true;                 // true: crop to fill, false: fit the whole picture
    float angle = 0.0f;                // tilt in radians
    ImU32 tint = IM_COL32(214, 232, 255, 255);   // placeholder / background colour
    ImU32 pin = IM_COL32(255, 92, 92, 255);
    const char* badge = nullptr;       // small white pill on the picture, e.g. "10 pictures"
    const char* label = nullptr;
    bool showRemove = false;           // round x button on the picture
};

// Returns 0 = nothing, 1 = card clicked, 2 = remove clicked.
int imageTile(const char* id, ImVec2 size, const std::string& path, const TileOptions& opt);

// Tilt and pin colour for the i-th card in a grid (alternating like the web version).
float tileAngle(int index);
ImU32 tilePin(int index);

// Finds an image under Color_by_Number\ by its title (fallback when the
// engine does not expose the file path).
std::string findArtworkByTitle(const std::string& title);
void invalidateArtworkIndex();

namespace detail {
    struct Rank0 {};
    struct Rank1 : Rank0 {};
    struct Rank2 : Rank1 {};
    struct Rank3 : Rank2 {};
    struct Rank4 : Rank3 {};

    // Picks whichever path member the engine's asset type happens to have.
    template <class A>
    auto pathOf(const A& a, Rank4) -> decltype(std::string(a.sourcePath)) { return std::string(a.sourcePath); }
    template <class A>
    auto pathOf(const A& a, Rank3) -> decltype(std::string(a.filePath)) { return std::string(a.filePath); }
    template <class A>
    auto pathOf(const A& a, Rank2) -> decltype(std::string(a.path)) { return std::string(a.path); }
    template <class A>
    auto pathOf(const A& a, Rank1) -> decltype(std::string(a.imagePath)) { return std::string(a.imagePath); }
    template <class A>
    std::string pathOf(const A&, Rank0) { return std::string(); }
}

template <class Asset>
std::string artworkPath(const Asset& a) {
    std::string p = detail::pathOf(a, detail::Rank4{});
    if (p.empty()) p = findArtworkByTitle(a.title);
    return p;
}

} // namespace ui
