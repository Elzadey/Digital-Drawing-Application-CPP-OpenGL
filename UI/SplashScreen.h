#pragma once

#include "AppState.h"

namespace ui {

class SplashScreen {
public:
    // Fake-loads for kLoadSeconds, then shows "Get Started".
    // Get Started -> Home if already logged in, otherwise Login.
    void render(AppState& app, int windowWidth, int windowHeight) const;

    static constexpr float kLoadSeconds = 2.4f;
};

} // namespace ui
