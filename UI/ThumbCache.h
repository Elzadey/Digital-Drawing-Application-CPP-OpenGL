#pragma once

#include <string>
#include <type_traits>
#include <Imgui/imgui.h>

namespace ui {

struct TileOptions {
    bool cover = true;
    float rounding = 22.0f;
    ImU32 tint = IM_COL32(240, 238, 252, 255);
    const char* badge = nullptr;
    const char* label = nullptr;
    const char* sublabel = nullptr;
    bool showRemove = false;
};

namespace detail {
    template <typename T, typename = void>
    struct has_path : std::false_type {};
    template <typename T>
    struct has_path<T, decltype((void)std::declval<const T&>().path)> : std::true_type {};

    template <typename T, typename = void>
    struct has_filePath : std::false_type {};
    template <typename T>
    struct has_filePath<T, decltype((void)std::declval<const T&>().filePath)> : std::true_type {};

    template <typename T, typename = void>
    struct has_imagePath : std::false_type {};
    template <typename T>
    struct has_imagePath<T, decltype((void)std::declval<const T&>().imagePath)> : std::true_type {};

    template <typename T, typename = void>
    struct has_sourcePath : std::false_type {};
    template <typename T>
    struct has_sourcePath<T, decltype((void)std::declval<const T&>().sourcePath)> : std::true_type {};

    template <class Asset>
    inline typename std::enable_if<has_path<Asset>::value, std::string>::type
    extractPath(const Asset& a) { return std::string(a.path); }

    template <class Asset>
    inline typename std::enable_if<!has_path<Asset>::value && has_filePath<Asset>::value, std::string>::type
    extractPath(const Asset& a) { return std::string(a.filePath); }

    template <class Asset>
    inline typename std::enable_if<!has_path<Asset>::value && !has_filePath<Asset>::value && has_imagePath<Asset>::value, std::string>::type
    extractPath(const Asset& a) { return std::string(a.imagePath); }

    template <class Asset>
    inline typename std::enable_if<!has_path<Asset>::value && !has_filePath<Asset>::value && !has_imagePath<Asset>::value && has_sourcePath<Asset>::value, std::string>::type
    extractPath(const Asset& a) { return std::string(a.sourcePath); }

    template <class Asset>
    inline typename std::enable_if<!has_path<Asset>::value && !has_filePath<Asset>::value && !has_imagePath<Asset>::value && !has_sourcePath<Asset>::value, std::string>::type
    extractPath(const Asset&) { return std::string(); }
}

template <class Asset>
inline std::string artworkPath(const Asset& a) {
    return detail::extractPath(a);
}

inline void invalidateArtworkIndex() {}

// Returns 1 when clicked, 2 when remove button clicked, 0 otherwise.
int imageTile(const char* id, ImVec2 size, const std::string& imagePath, const TileOptions& opts = TileOptions());

} // namespace ui