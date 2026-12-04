#pragma once

#include <string>

namespace ui {

// Every screen in the platform. Phases 1-3 are implemented first;
// the rest are placeholders so navigation never needs to change later.
enum class Screen {
    Splash,
    Login,
    Home,
    ColorTogether,   // Phase 4 - categories
    Gallery,         // Phase 5 - drawings gallery
    ColoringBoard,   // Phase 6 - existing Color-by-Number workspace
    DrawTogether,    // Phase 7 - create / join room
    DrawingBoard     // Phase 8 - existing Free Canvas workspace
};

struct UserSession {
    bool loggedIn = false;
    bool isGuest = false;
    std::string displayName = "Guest";
    int avatar = 0;               // index of the animal buddy (see Icons.h)
    std::string email;
};

class AppState {
public:
    Screen current() const { return current_; }
    Screen previous() const { return previous_; }

    void navigate(Screen s) {
        if (s == current_) return;
        previous_ = current_;
        current_ = s;
        screenTime_ = 0.0f;
    }

    void back() { navigate(previous_); }

    // Call once per frame with the frame delta (ImGui::GetIO().DeltaTime).
    void tick(float dt) { screenTime_ += dt; }
    float screenTime() const { return screenTime_; }

    bool isWorkspace() const {
        return current_ == Screen::ColoringBoard || current_ == Screen::DrawingBoard;
    }

    void logout() {
        session_ = UserSession{};
        navigate(Screen::Login);
    }

    UserSession& session() { return session_; }
    const UserSession& session() const { return session_; }

    bool isArabic = false;

private:
    Screen current_ = Screen::Splash;
    Screen previous_ = Screen::Splash;
    float screenTime_ = 0.0f;
    UserSession session_;
};

} // namespace ui
