#include "Motor/common/input/input.h"

std::array<bool, GLFW_KEY_LAST + 1> Input::keys_{false};
std::array<bool, GLFW_KEY_LAST + 1> Input::previousKeys_{};

std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> Input::mouseButtons_{};

glm::vec2 Input::mouse_position_;
glm::vec2 Input::previous_mouse_position_;
glm::vec2 Input::mouse_delta_;



void Input::Init(GLFWwindow* window)
{
    double x, y;
    glfwGetCursorPos(window, &x, &y);
    previous_mouse_position_ = mouse_position_ = glm::vec2(x, y);
    mouse_delta_ = glm::vec2(0.f);
    glfwSetKeyCallback(window, KeyCallback);
    glfwSetMouseButtonCallback(window, MouseButtonCallback);
    glfwSetCursorPosCallback(window, MousePosition);
}


void Input::Update()
{
    previousKeys_ = keys_;

    mouse_delta_ = mouse_position_ - previous_mouse_position_;

    previous_mouse_position_ = mouse_position_;

}

void Input::KeyCallback( GLFWwindow* window,  int key, int scancode,int action, int mods)
{
    if (key < 0 || key > GLFW_KEY_LAST)
        return;

    if (action == GLFW_PRESS)
    {
        keys_[key] = true;
    }
    else if (action == GLFW_RELEASE)
    {
        keys_[key] = false;
    }
}

void Input::MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{

    if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST)
        return;

    if (action == GLFW_PRESS)
    {
        mouseButtons_[button] = true;
    }
    else if (action == GLFW_RELEASE)
    {
        mouseButtons_[button] = false;
    }

}
void Input::MousePosition(GLFWwindow* window, double xpos, double ypos)
{
      mouse_position_.x = xpos;
      mouse_position_.y = ypos;
}


bool Input::IsKeyDown(Key key)
{
    int glfwKey = static_cast<int>(key);

    if (glfwKey < 0 || glfwKey > GLFW_KEY_LAST)
        return false;

    return keys_[glfwKey];
}

bool Input::IsKeyPressed(Key key)
{
    int glfwKey = static_cast<int>(key);

    if (glfwKey < 0 || glfwKey > GLFW_KEY_LAST)
        return false;

    return keys_[glfwKey] && !previousKeys_[glfwKey];
}

bool Input::IsKeyReleased(Key key)
{
    int glfwKey = static_cast<int>(key);

    if (glfwKey < 0 || glfwKey > GLFW_KEY_LAST)
        return false;

    return !keys_[glfwKey] && previousKeys_[glfwKey];
}


bool Input::IsMouseButtonDown(int button)
{
    if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST)
        return false;

    return mouseButtons_[button];
}

glm::vec2 Input::GetMousePosition(){
    return mouse_position_;
}


glm::vec2 Input::GetMouseDelta() {
    return mouse_delta_;
}
