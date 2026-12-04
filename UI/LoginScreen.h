#pragma once

#include <string>
#include "AppState.h"

namespace ui {

// Kept for compatibility with Application.cpp (the new sign-in needs no backend).
struct LoginContext {
    bool (*authenticate)(const char* email, const char* password, bool isSignUp,
                         std::string& displayName, std::string& errorOut, void* userData) = nullptr;
    void* userData = nullptr;
};

// "ColorTogether"-style entry: pick a nickname and an animal buddy, then play.
// No email, no password. The choice is remembered in profile.txt.
class LoginScreen {
public:
    void render(AppState& app, int windowWidth, int windowHeight, LoginContext& ctx);

private:
    void loadProfile();
    void saveProfile() const;

    bool loaded_ = false;
    char nick_[15] = "";
    int avatar_ = 0;
};

} // namespace ui
