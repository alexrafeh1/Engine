#include "../deps/glm/glm.hpp"
#include <nlohmann/json.hpp>

#ifndef __COLLIDER_COMPONENT_H__
#define __COLLIDER_COMPONENT_H__ 1

class TransformComponent;
class RigidBodyComponent;


enum class ColliderType
{
    Box,
    Sphere
};

struct CollisionInfo {
    glm::vec3 normal{ 0.0f };
    float penetration = 0.0f;
    bool hit = false;
};

class ColliderComponent{
public:
    void Serialize(nlohmann::json& json);
    void Deserialize(const nlohmann::json& json, struct DeserializeContext& context);

        CollisionInfo CheckCollision(
             TransformComponent* tA,
             ColliderComponent* cA,
             TransformComponent* tB,
             ColliderComponent* cB
        );


        void ResolveCollision(
            TransformComponent* tA,
            RigidBodyComponent* rbA,
            TransformComponent* tB,
            RigidBodyComponent* rbB,
            const CollisionInfo& contact
        );


        ColliderType type = ColliderType::Box;
        glm::vec3 halfExtent{ 0.5f };
        glm::vec3 size = {1.0f,1.0f,1.0f};
        glm::vec3 offset = glm::vec3{ 0.0f };
        float radius = 0.5f;

        bool isTrigger = false;
    };

#endif // !__COLLIDER_COMPONENT_H__


