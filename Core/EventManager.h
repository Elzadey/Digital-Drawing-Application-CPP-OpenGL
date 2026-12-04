#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>

class Application;

class EventManager {
public:
    EventManager();

    void attachToWindow(GLFWwindow* window, Application* app);

    float getMouseX() const;
    float getMouseY() const;
    void getMouseNdc(int viewportWidth, int viewportHeight, float& outNdcX, float& outNdcY) const;

    bool isLeftMouseDown() const;
    bool wasLeftMouseJustPressed() const;
    bool wasLeftMouseJustReleased() const;

    void beginFrame(GLFWwindow* window);

private:
    static void onFramebufferSize(GLFWwindow* window, int width, int height);
    static void onCursorPos(GLFWwindow* window, double xpos, double ypos);
    static void onKey(GLFWwindow* window, int key, int scancode, int action, int mods);

    Application* app_;
    float mouseX_;
    float mouseY_;
    bool leftDown_;
    bool prevLeftDown_;
    bool justPressed_;
    bool justReleased_;
};
