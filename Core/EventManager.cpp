#include "EventManager.h"
#include "Application.h"
#include <iostream>

EventManager::EventManager()
    : app_(nullptr),
    mouseX_(0.0f),
    mouseY_(0.0f),
    leftDown_(false),
    prevLeftDown_(false),
    justPressed_(false),
    justReleased_(false) {
}

void EventManager::attachToWindow(GLFWwindow* window, Application* app) {
    app_ = app;
    if (!window) return;
    glfwSetWindowUserPointer(window, this);
    glfwSetFramebufferSizeCallback(window, onFramebufferSize);
    glfwSetCursorPosCallback(window, onCursorPos);
    glfwSetKeyCallback(window, onKey);
}

float EventManager::getMouseX() const {
    return mouseX_;
}

float EventManager::getMouseY() const {
    return mouseY_;
}

void EventManager::getMouseNdc(int viewportWidth, int viewportHeight, float& outNdcX, float& outNdcY) const {
    float w = (viewportWidth > 0) ? static_cast<float>(viewportWidth) : 1.0f;
    float h = (viewportHeight > 0) ? static_cast<float>(viewportHeight) : 1.0f;
    outNdcX = (2.0f * mouseX_) / w - 1.0f;
    outNdcY = 1.0f - (2.0f * mouseY_) / h;
}

bool EventManager::isLeftMouseDown() const {
    return leftDown_;
}

bool EventManager::wasLeftMouseJustPressed() const {
    return justPressed_;
}

bool EventManager::wasLeftMouseJustReleased() const {
    return justReleased_;
}

void EventManager::beginFrame(GLFWwindow* window) {
    if (!window) return;

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, true);
    }

    leftDown_ = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
    justPressed_ = leftDown_ && !prevLeftDown_;
    justReleased_ = !leftDown_ && prevLeftDown_;
    prevLeftDown_ = leftDown_;
}

void EventManager::onFramebufferSize(GLFWwindow* window, int width, int height) {
    EventManager* self = static_cast<EventManager*>(glfwGetWindowUserPointer(window));
    if (self && self->app_) {
        self->app_->handleResize(width, height);
    }
}

void EventManager::onCursorPos(GLFWwindow* window, double xpos, double ypos) {
    EventManager* self = static_cast<EventManager*>(glfwGetWindowUserPointer(window));
    if (self) {
        self->mouseX_ = static_cast<float>(xpos);
        self->mouseY_ = static_cast<float>(ypos);
        std::cout << "Cursor at: (" << xpos << ", " << ypos << ")\n";
    }
}

void EventManager::onKey(GLFWwindow* window, int key, int scancode, int action, int mods) {
    (void)scancode;
    EventManager* self = static_cast<EventManager*>(glfwGetWindowUserPointer(window));
    if (action == GLFW_PRESS) {
        std::cout << "Key pressed: " << key << std::endl;
        if (self && self->app_) {
            self->app_->handleKeyPress(key, mods);
        }
    }
    else if (action == GLFW_RELEASE) {
        std::cout << "Key released: " << key << std::endl;
    }
}