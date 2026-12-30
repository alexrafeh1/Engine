#ifndef MOTOR_SHADOW_PROJECTION_H
#define MOTOR_SHADOW_PROJECTION_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <initializer_list>

struct ShadowProjection {
    glm::mat4 light_space{1.0f};
    // Directional: world units per texel. Spot: world units per texel at w=1.
    float texel_world_size = 0.0f;
    float shadow_distance = 0.0f; // View-space distance, directional only.
};

namespace ShadowMath {

inline glm::vec3 Direction(const glm::vec3& direction)
{
    return glm::length(direction) > 0.0001f
        ? glm::normalize(direction) : glm::vec3(0, 0, -1);
}

inline glm::vec3 Up(const glm::vec3& direction)
{
    return glm::abs(direction.y) > 0.99f
        ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);
}

// Fit a rotation-invariant sphere around the visible part of the camera frustum.
// OpenGL perspective projections use [-1, 1] for clip-space z.
inline ShadowProjection Directional(const glm::mat4& projection, const glm::mat4& view,
    const glm::vec3& lightDirection, float distance, int resolution)
{
    const glm::mat4 inverseProjection = glm::inverse(projection);
    const auto unproject = [&](float x, float y, float z) {
        const glm::vec4 p = inverseProjection * glm::vec4(x, y, z, 1);
        return glm::vec3(p) / p.w;
    };

    const float nearDepth = -unproject(0, 0, -1).z;
    const float farDepth = -unproject(0, 0, 1).z;
    const float shadowDistance = glm::min(farDepth, glm::max(distance, nearDepth + 0.01f));
    const float fraction = glm::clamp((shadowDistance - nearDepth) /
        glm::max(farDepth - nearDepth, 0.0001f), 0.0f, 1.0f);

    glm::vec3 corners[8];
    glm::vec3 center(0.0f);
    int index = 0;
    for (float y : {-1.0f, 1.0f}) {
        for (float x : {-1.0f, 1.0f}) {
            const glm::vec3 nearCorner = unproject(x, y, -1);
            const glm::vec3 farCorner = glm::mix(nearCorner, unproject(x, y, 1), fraction);
            corners[index++] = nearCorner;
            corners[index++] = farCorner;
            center += nearCorner + farCorner;
        }
    }
    center /= 8.0f;

    float radius = 0.0f;
    for (const auto& corner : corners)
        radius = glm::max(radius, glm::length(corner - center));

    // Reserve room for texel snapping and PCF at the edge of the frustum.
    const float size = float(glm::max(resolution, 16));
    radius = std::ceil(radius * size / (size - 12.0f) * 16.0f) / 16.0f;
    radius = glm::max(radius, 0.0625f);
    const float texelSize = 2.0f * radius / size;

    const glm::vec3 direction = Direction(lightDirection);
    const glm::mat4 rotation = glm::lookAt(glm::vec3(0), direction, Up(direction));
    const glm::vec3 worldCenter = glm::vec3(glm::inverse(view) * glm::vec4(center, 1));
    glm::vec3 lightCenter = glm::vec3(rotation * glm::vec4(worldCenter, 1));
    lightCenter.x = std::round(lightCenter.x / texelSize) * texelSize;
    lightCenter.y = std::round(lightCenter.y / texelSize) * texelSize;

    // Include potential off-camera casters upstream of the visible receivers.
    const float casterPadding = glm::max(10.0f, shadowDistance);
    const float nearPlane = 0.1f;
    const glm::mat4 lightView = glm::translate(glm::mat4(1), glm::vec3(
        -lightCenter.x, -lightCenter.y, -lightCenter.z - radius - casterPadding - nearPlane)) * rotation;
    const glm::mat4 lightProjection = glm::ortho(-radius, radius, -radius, radius,
        nearPlane, 2.0f * radius + casterPadding + nearPlane);

    return {lightProjection * lightView, texelSize, shadowDistance};
}

inline ShadowProjection Spot(const glm::vec3& position, const glm::vec3& lightDirection,
    float outerCutoff, float radius, int resolution)
{
    const glm::vec3 direction = Direction(lightDirection);
    const float halfFov = glm::acos(glm::clamp(outerCutoff, 0.01f, 0.9999f));
    const float farPlane = glm::max(0.11f, radius);
    const float nearPlane = glm::min(0.1f, farPlane * 0.1f);
    const glm::mat4 view = glm::lookAt(position, position + direction, Up(direction));
    return {glm::perspective(2.0f * halfFov, 1.0f, nearPlane, farPlane) * view,
        2.0f * glm::tan(halfFov) / float(glm::max(resolution, 1)), 0.0f};
}

} // namespace ShadowMath
#endif
