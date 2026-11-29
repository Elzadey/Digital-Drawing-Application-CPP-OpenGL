#pragma once

#include <vector>
#include <string>
#include "../../Color4.h"

struct PaletteSwatch {
    std::string name;
    Color4 color;
};

class ColorManagementEngine {
public:
    ColorManagementEngine();

    // Active & secondary colors
    void setActiveColor(const Color4& col);
    Color4 getActiveColor() const;

    void setPreviousColor(const Color4& col);
    Color4 getPreviousColor() const;

    void swapColors();

    // Background color
    void setBackgroundColor(const Color4& col);
    Color4 getBackgroundColor() const;

    // Custom palette management
    const std::vector<PaletteSwatch>& getPalette() const;
    void addSwatch(const std::string& name, const Color4& col);
    void removeSwatch(int index);
    bool selectSwatch(int index, bool applyToPreviousWhenEraser = false, bool isEraserMode = false);

    // Color picker from RGB/RGBA pixel buffer (bottom-left or top-left origin)
    bool pickColorFromRgbBuffer(const unsigned char* rgbBuffer, int width, int height,
        int x, int y, bool flipY = true, bool setAsActive = true);

    // Color matching helper with tolerance [0..255]
    static unsigned char floatToByte(float v);
    static bool colorsMatchRgb(unsigned char r1, unsigned char g1, unsigned char b1,
        unsigned char r2, unsigned char g2, unsigned char b2,
        int tolerance);

private:
    Color4 activeColor_;
    Color4 previousColor_;
    Color4 backgroundColor_;
    std::vector<PaletteSwatch> palette_;
};