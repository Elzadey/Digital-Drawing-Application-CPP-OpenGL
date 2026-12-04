#pragma once

#include <Imgui/imgui.h>

namespace ui {

enum class Icon {
    Back,
    Brush,
    Pencil,
    Palette,
    Home,
    Layers,
    Symmetry,
    Sliders
};

static const int kAnimalCount = 10;

inline const char* animalName(int idx) {
    static const char* kNames[kAnimalCount] = {
        "Fox", "Cat", "Dog", "Bear", "Bunny",
        "Owl", "Panda", "Frog", "Koala", "Penguin"
    };
    int i = ((idx % kAnimalCount) + kAnimalCount) % kAnimalCount;
    return kNames[i];
}

void drawIcon(ImDrawList* dl, Icon icon, ImVec2 center, float size, ImU32 col);
bool iconButton(const char* id, Icon icon, bool active, float size, const char* tooltip = nullptr);
void drawAvatar(ImDrawList* dl, ImVec2 center, float radius, int animalIdx);

} // namespace ui