#pragma once

#include "AppState.h"

namespace ui {

class SplashScreen {
public:
    // Fake-loads for kLoadSeconds, then shows "Get Started" (-> the play card).
    void render(AppState& app, int windowWidth, int windowHeight) const;

    static constexpr float kLoadSeconds = 2.4f;
};

} // namespace ui
