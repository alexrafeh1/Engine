#include "Motor/common/dev/camera.h"
#include "Motor/common/input/input.h"

void Camera::Update(float dt, int w, int h)
{

    if (Input::IsMouseButtonDown(1))
    {
        glm::vec2 mouseDelta = Input::GetMouseDelta();

        yaw += mouseDelta.x * sensitivity;
        pitch -= mouseDelta.y * sensitivity;

        pitch = glm::clamp(
            pitch,
            -glm::half_pi<float>() + 0.01f,
            glm::half_pi<float>() - 0.01f
        );
    }

    glm::vec3 direction;

    direction.x = cos(yaw) * cos(pitch);
    direction.y = sin(pitch);
    direction.z = sin(yaw) * cos(pitch);

    forward = glm::normalize(direction);

    glm::vec3 right = glm::normalize(
        glm::cross(forward, up)
    );

    float velocity = speed * dt;

    if (Input::IsKeyDown(Key::W))
        position += forward * velocity;

    if (Input::IsKeyDown(Key::S))
        position -= forward * velocity;

    if (Input::IsKeyDown(Key::A))
        position -= right * velocity;

    if (Input::IsKeyDown(Key::D))
        position += right * velocity;

    if (Input::IsKeyDown(Key::E))
        position += up * velocity;

    if (Input::IsKeyDown(Key::Q))
        position -= up * velocity;
}