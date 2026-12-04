#include "ColorManagementEngine.h"
#include <cmath>

ColorManagementEngine::ColorManagementEngine()
    : activeColor_(0.0f, 0.0f, 0.0f, 1.0f),
    previousColor_(0.0f, 0.0f, 0.0f, 1.0f),
    backgroundColor_(1.0f, 1.0f, 1.0f, 1.0f) {
    palette_.push_back({ "Blk", Color4(0.0f, 0.0f, 0.0f, 1.0f) });
    palette_.push_back({ "Wht", Color4(1.0f, 1.0f, 1.0f, 1.0f) });
    palette_.push_back({ "Red", Color4(0.9f, 0.1f, 0.1f, 1.0f) });
    palette_.push_back({ "Grn", Color4(0.1f, 0.7f, 0.2f, 1.0f) });
    palette_.push_back({ "Blu", Color4(0.1f, 0.4f, 0.9f, 1.0f) });
    palette_.push_back({ "Yel", Color4(1.0f, 0.85f, 0.1f, 1.0f) });
    palette_.push_back({ "Org", Color4(0.95f, 0.5f, 0.1f, 1.0f) });
}

void ColorManagementEngine::setActiveColor(const Color4& col) {
    activeColor_ = col;
}

Color4 ColorManagementEngine::getActiveColor() const {
    return activeColor_;
}

void ColorManagementEngine::setPreviousColor(const Color4& col) {
    previousColor_ = col;
}

Color4 ColorManagementEngine::getPreviousColor() const {
    return previousColor_;
}

void ColorManagementEngine::swapColors() {
    Color4 temp = activeColor_;
    activeColor_ = previousColor_;
    previousColor_ = temp;
}

void ColorManagementEngine::setBackgroundColor(const Color4& col) {
    backgroundColor_ = col;
}

Color4 ColorManagementEngine::getBackgroundColor() const {
    return backgroundColor_;
}

const std::vector<PaletteSwatch>& ColorManagementEngine::getPalette() const {
    return palette_;
}

void ColorManagementEngine::addSwatch(const std::string& name, const Color4& col) {
    palette_.push_back({ name, col });
}

void ColorManagementEngine::removeSwatch(int index) {
    if (index >= 0 && index < static_cast<int>(palette_.size()) && palette_.size() > 1) {
        palette_.erase(palette_.begin() + index);
    }
}

bool ColorManagementEngine::selectSwatch(int index, bool applyToPreviousWhenEraser, bool isEraserMode) {
    if (index < 0 || index >= static_cast<int>(palette_.size())) {
        return false;
    }
    if (applyToPreviousWhenEraser && isEraserMode) {
        previousColor_ = palette_[index].color;
    }
    else {
        previousColor_ = activeColor_;
        activeColor_ = palette_[index].color;
    }
    return true;
}

bool ColorManagementEngine::pickColorFromRgbBuffer(const unsigned char* rgbBuffer, int width, int height,
    int x, int y, bool flipY, bool setAsActive) {
    if (!rgbBuffer || width <= 0 || height <= 0) return false;
    if (x < 0 || x >= width || y < 0 || y >= height) return false;

    int row = flipY ? ((height - 1) - y) : y;
    int idx = (row * width + x) * 3;

    Color4 picked(
        static_cast<float>(rgbBuffer[idx]) / 255.0f,
        static_cast<float>(rgbBuffer[idx + 1]) / 255.0f,
        static_cast<float>(rgbBuffer[idx + 2]) / 255.0f,
        1.0f
    );

    if (setAsActive) {
        previousColor_ = activeColor_;
        activeColor_ = picked;
    }
    return true;
}

unsigned char ColorManagementEngine::floatToByte(float v) {
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    return static_cast<unsigned char>(v * 255.0f);
}

bool ColorManagementEngine::colorsMatchRgb(unsigned char r1, unsigned char g1, unsigned char b1,
    unsigned char r2, unsigned char g2, unsigned char b2,
    int tolerance) {
    int tol = (tolerance < 0) ? 0 : tolerance;
    int dr = std::abs(static_cast<int>(r1) - static_cast<int>(r2));
    int dg = std::abs(static_cast<int>(g1) - static_cast<int>(g2));
    int db = std::abs(static_cast<int>(b1) - static_cast<int>(b2));
    return (dr <= tol && dg <= tol && db <= tol);
}