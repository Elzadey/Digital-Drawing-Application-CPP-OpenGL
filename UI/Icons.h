#pragma once

#include <Imgui/imgui.h>

namespace ui {

enum class Icon {
    // tools
    Pencil, Brush, Eraser, Bucket, Picker,
    Line, Rect, Circle, Ellipse, Triangle, Polygon, Arc, Polyline, Bezier,
    Move, Select, Transform, EditPts,
    // sidebar sections
    Sliders, Palette, Layers, Film, Symmetry,
    // actions
    Undo, Redo, Home, Save, Back,
    // decoration
    Heart, Star, Flower
};

constexpr int kAnimalCount = 10;

// Vector icons drawn with the ImGui draw list (no image files needed).
void drawIcon(ImDrawList* dl, Icon icon, ImVec2 center, float size, ImU32 color);

// Square icon button. Returns true when clicked.
bool iconButton(const char* id, Icon icon, bool active, float size, const char* tooltip = nullptr);

// Round sticker button (white circle, ink border, hard shadow). Returns true when clicked.
bool circleIconButton(const char* id, Icon icon, float size);

// Animal buddies (fox, bunny, bear, cat, panda, frog, penguin, octopus, whale, unicorn).
void drawAvatar(ImDrawList* dl, ImVec2 center, float radius, int animalId);
const char* animalName(int animalId);

} // namespace ui
