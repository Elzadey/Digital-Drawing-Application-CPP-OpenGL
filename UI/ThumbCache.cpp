#include "ThumbCache.h"
#include "AppTheme.h"
#include "Icons.h"

#include <glad/glad.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "stb_image.h"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cstdint>
#include <vector>

namespace ui {

ThumbCache& ThumbCache::get() {
    static ThumbCache instance;
    return instance;
}

void ThumbCache::beginFrame() {
    budget_ = 1;
}

bool ThumbCache::load(const std::string& path, Entry& e) {
    int w = 0, h = 0, n = 0;
    unsigned char* src = stbi_load(path.c_str(), &w, &h, &n, 4);
    if (!src || w <= 0 || h <= 0) {
        if (src) stbi_image_free(src);
        return false;
    }

    const int maxSide = 384;
    int tw = w, th = h;
    if (std::max(w, h) > maxSide) {
        const float s = static_cast<float>(maxSide) / static_cast<float>(std::max(w, h));
        tw = std::max(1, static_cast<int>(w * s));
        th = std::max(1, static_cast<int>(h * s));
    }

    std::vector<unsigned char> out(static_cast<size_t>(tw) * th * 4);
    for (int oy = 0; oy < th; ++oy) {
        const int y0 = oy * h / th;
        const int y1 = std::max(y0 + 1, (oy + 1) * h / th);
        for (int ox = 0; ox < tw; ++ox) {
            const int x0 = ox * w / tw;
            const int x1 = std::max(x0 + 1, (ox + 1) * w / tw);
            long long sr = 0, sg = 0, sb = 0;
            int count = 0;
            for (int y = y0; y < y1 && y < h; ++y) {
                const unsigned char* row = src + static_cast<size_t>(y) * w * 4;
                for (int x = x0; x < x1 && x < w; ++x) {
                    const unsigned char* px = row + x * 4;
                    const int a = px[3];
                    // blend over white so transparent line-art looks right
                    sr += (px[0] * a + 255 * (255 - a)) / 255;
                    sg += (px[1] * a + 255 * (255 - a)) / 255;
                    sb += (px[2] * a + 255 * (255 - a)) / 255;
                    ++count;
                }
            }
            if (count == 0) count = 1;
            unsigned char* dst = &out[(static_cast<size_t>(oy) * tw + ox) * 4];
            dst[0] = static_cast<unsigned char>(sr / count);
            dst[1] = static_cast<unsigned char>(sg / count);
            dst[2] = static_cast<unsigned char>(sb / count);
            dst[3] = 255;
        }
    }
    stbi_image_free(src);

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, tw, th, 0, GL_RGBA, GL_UNSIGNED_BYTE, out.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glBindTexture(GL_TEXTURE_2D, 0);

    e.tex = tex;
    e.w = tw;
    e.h = th;
    return true;
}

bool ThumbCache::draw(ImDrawList* dl, const std::string& path, ImVec2 a, ImVec2 b, float rounding, bool cover) {
    if (path.empty() || !ImGui::IsRectVisible(a, b)) return false;

    auto it = map_.find(path);
    if (it == map_.end()) {
        if (budget_ <= 0) return false;
        --budget_;
        Entry e;
        if (!load(path, e)) e.failed = true;
        it = map_.emplace(path, e).first;
    }
    const Entry& e = it->second;
    if (e.failed || e.tex == 0) return false;

    const float tw = b.x - a.x;
    const float th = b.y - a.y;
    const ImTextureID id = (ImTextureID)(intptr_t)e.tex;

    if (cover) {
        const float ia = static_cast<float>(e.w) / static_cast<float>(e.h);
        const float ta = tw / th;
        float u0 = 0.0f, v0 = 0.0f, u1 = 1.0f, v1 = 1.0f;
        if (ia > ta) {
            const float f = ta / ia;
            u0 = (1.0f - f) * 0.5f;
            u1 = 1.0f - u0;
        }
        else {
            const float f = ia / ta;
            v0 = (1.0f - f) * 0.5f;
            v1 = 1.0f - v0;
        }
        dl->AddImageRounded(id, a, b, ImVec2(u0, v0), ImVec2(u1, v1), IM_COL32_WHITE, rounding);
    }
    else {
        const float s = std::min(tw / static_cast<float>(e.w), th / static_cast<float>(e.h));
        const ImVec2 sz(e.w * s, e.h * s);
        const ImVec2 p0(a.x + (tw - sz.x) * 0.5f, a.y + (th - sz.y) * 0.5f);
        const ImVec2 p1(p0.x + sz.x, p0.y + sz.y);
        dl->AddImageRounded(id, p0, p1, ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE, rounding * 0.4f);
    }
    return true;
}

// ---------------------------------------------------------------------------
// Polaroid tile
// ---------------------------------------------------------------------------
float tileAngle(int index) {
    return ((index % 2 == 0) ? -2.0f : 1.5f) * 0.0174533f;
}

ImU32 tilePin(int index) {
    static const ImU32 pins[5] = {
        IM_COL32(255, 92, 92, 255), IM_COL32(255, 210, 63, 255), IM_COL32(60, 199, 192, 255),
        IM_COL32(255, 143, 184, 255), IM_COL32(111, 66, 217, 255)
    };
    return pins[((index % 5) + 5) % 5];
}

int imageTile(const char* id, ImVec2 size, const std::string& path, const TileOptions& o) {
    ImGui::PushID(id);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float side = 12.0f, top = 20.0f;
    const float labelH = o.label ? 54.0f : 14.0f;
    int result = 0;
    bool rmHover = false;

    if (o.showRemove) {
        ImGui::SetCursorScreenPos(ImVec2(origin.x + size.x - side - 34.0f, origin.y + top + 8.0f));
        if (ImGui::InvisibleButton("##rm", ImVec2(28.0f, 28.0f))) result = 2;
        rmHover = ImGui::IsItemHovered();
        ImGui::SetCursorScreenPos(origin);
    }
    if (ImGui::InvisibleButton("##tile", size) && result == 0) result = 1;
    const bool hov = ImGui::IsItemHovered() || rmHover;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 ink = theme::U32(theme::Ink);
    const float lift = hov ? -5.0f : 0.0f;
    const ImVec2 p0(origin.x, origin.y + lift);
    const ImVec2 p1(origin.x + size.x, origin.y + size.y + lift);
    const ImVec2 center((p0.x + p1.x) * 0.5f, (p0.y + p1.y) * 0.5f);

    const int v0 = theme::rotBegin(dl);

    // soft offset shadow, then the white card
    dl->AddRectFilled(ImVec2(p0.x + 5, p0.y + 6), ImVec2(p1.x + 5, p1.y + 6), IM_COL32(31, 20, 101, 64), 18.0f);
    dl->AddRectFilled(p0, p1, IM_COL32(255, 255, 255, 255), 18.0f);

    // picture
    const ImVec2 i0(p0.x + side, p0.y + top);
    const ImVec2 i1(p1.x - side, p1.y - labelH);
    dl->AddRectFilled(i0, i1, o.cover ? o.tint : IM_COL32(255, 255, 255, 255), 10.0f);
    const bool ok = ThumbCache::get().draw(dl, path, ImVec2(i0.x + 3, i0.y + 3), ImVec2(i1.x - 3, i1.y - 3), 8.0f, o.cover);
    if (!ok) {
        drawIcon(dl, Icon::Palette, ImVec2((i0.x + i1.x) * 0.5f, (i0.y + i1.y) * 0.5f), 48.0f, IM_COL32(31, 20, 101, 90));
    }
    dl->AddRect(i0, i1, ink, 10.0f, 0, 3.0f);

    if (o.badge) {
        const ImVec2 ts = theme::displaySize(15.0f, o.badge);
        const ImVec2 b0(i0.x + 10.0f, i0.y + 10.0f);
        const ImVec2 b1(b0.x + ts.x + 20.0f, b0.y + 28.0f);
        dl->AddRectFilled(b0, b1, IM_COL32(255, 255, 255, 245), 14.0f);
        dl->AddRect(b0, b1, ink, 14.0f, 0, 2.0f);
        theme::displayText(dl, ImVec2(b0.x + 10.0f, b0.y + (28.0f - ts.y) * 0.5f), 15.0f, ink, o.badge);
    }

    if (o.showRemove) {
        const ImVec2 rc(i1.x - 20.0f, i0.y + 22.0f);
        dl->AddCircleFilled(rc, 14.0f, rmHover ? theme::U32(theme::Coral) : IM_COL32(255, 255, 255, 240));
        dl->AddCircle(rc, 14.0f, ink, 0, 2.5f);
        dl->AddLine(ImVec2(rc.x - 5.0f, rc.y - 5.0f), ImVec2(rc.x + 5.0f, rc.y + 5.0f), ink, 2.5f);
        dl->AddLine(ImVec2(rc.x - 5.0f, rc.y + 5.0f), ImVec2(rc.x + 5.0f, rc.y - 5.0f), ink, 2.5f);
    }

    if (o.label) {
        float fs = 20.0f;
        ImVec2 ts = theme::displaySize(fs, o.label);
        const float maxW = size.x - 24.0f;
        if (ts.x > maxW) {
            fs = std::max(12.0f, fs * maxW / ts.x);
            ts = theme::displaySize(fs, o.label);
        }
        theme::displayText(dl, ImVec2(p0.x + (size.x - ts.x) * 0.5f, i1.y + (labelH - ts.y) * 0.5f + 2.0f), fs, ink, o.label);
    }

    dl->AddRect(p0, p1, hov ? theme::U32(theme::Violet) : ink, 18.0f, 0, 3.0f);

    // pin
    const ImVec2 pc(center.x, p0.y + 1.0f);
    dl->AddCircleFilled(pc, 13.0f, o.pin);
    dl->AddCircle(pc, 13.0f, ink, 0, 3.0f);
    dl->AddCircleFilled(ImVec2(pc.x - 4.0f, pc.y - 4.0f), 3.0f, IM_COL32(255, 255, 255, 140));

    theme::rotEnd(dl, v0, center, o.angle);

    ImGui::PopID();
    return result;
}

// ---------------------------------------------------------------------------
// Artwork lookup by title
// ---------------------------------------------------------------------------
namespace {
    std::unordered_map<std::string, std::string> g_index;
    bool g_indexBuilt = false;

    std::string normalize(const std::string& s) {
        std::string out;
        for (unsigned char ch : s) {
            if (std::isalnum(ch)) out.push_back(static_cast<char>(std::tolower(ch)));
        }
        return out;
    }

    bool hasImageExt(const std::string& name) {
        const size_t dot = name.find_last_of('.');
        if (dot == std::string::npos) return false;
        std::string ext;
        for (size_t i = dot + 1; i < name.size(); ++i) {
            ext.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(name[i]))));
        }
        return ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "bmp";
    }

    void scanDir(const std::string& dir, int depth) {
        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA((dir + "\\*").c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) return;
        do {
            const std::string name = fd.cFileName;
            if (name == "." || name == "..") continue;
            const std::string full = dir + "\\" + name;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                if (depth < 4) scanDir(full, depth + 1);
            }
            else if (hasImageExt(name)) {
                const size_t dot = name.find_last_of('.');
                g_index[normalize(name.substr(0, dot))] = full;
            }
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
}

void invalidateArtworkIndex() {
    g_index.clear();
    g_indexBuilt = false;
}

std::string findArtworkByTitle(const std::string& title) {
    if (!g_indexBuilt) {
        g_indexBuilt = true;
        scanDir("Color_by_Number", 0);
    }
    const std::string key = normalize(title);
    if (key.empty()) return std::string();
    auto it = g_index.find(key);
    if (it != g_index.end()) return it->second;
    if (key.size() >= 3) {
        for (const auto& kv : g_index) {
            if (kv.first.find(key) != std::string::npos || key.find(kv.first) != std::string::npos) {
                return kv.second;
            }
        }
    }
    return std::string();
}

} // namespace ui
