#include "../deps/glm/glm.hpp"

#ifndef __COLLIDER_COMPONENT_H__
#define __COLLIDER_COMPONENT_H__ 1

enum class ColliderType
{
    Box,
    Sphere
};

class ColliderComponent{
    public:
        ColliderType type = ColliderType::Box;
        glm::vec3 halfExtent{ 0.5f };
        glm::vec3 size = {1.0f,1.0f,1.0f};
        glm::vec3 offset = glm::vec3{ 0.0f };
        float radius = 0.5f;

        bool isTrigger = false;
    };

#endif // !__COLLIDER_COMPONENT_H__


