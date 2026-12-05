#pragma once

#include <string>
#include "AppState.h"

namespace ui {

struct LoginContext {
    // Called when the player presses Play. mode: 0 color together, 1 color by number,
    // 2 draw together, 3 just you.
    void (*onPlay)(int mode, void* userData) = nullptr;
    void* userData = nullptr;
};

// The "play card": nickname, animal buddy, mode, round timer, Play / Join with a code.
// No email or password. The choice is remembered in profile.txt.
class LoginScreen {
public:
    void render(AppState& app, int windowWidth, int windowHeight, LoginContext& ctx);

private:
    void loadProfile();
    void saveProfile() const;

    bool loaded_ = false;
    char nick_[15] = "";
    int avatar_ = 0;
    int mode_ = 0;
    int timer_ = 0;
    bool joinOpen_ = false;
    char code_[13] = "";
    std::string joinMsg_;
};

} // namespace ui
