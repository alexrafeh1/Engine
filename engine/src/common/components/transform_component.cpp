#include "Motor/common/components/transform_component.h"
#include "Motor/common/manager/ecs_manager.h"

TransformComponent::TransformComponent()
{
    position_ = { 0.0f,0.0f,0.0f };
    rotation_ = { 0.0f,0.0f,0.0f };
    scale_ = { 1.0f,1.0f,1.0f };
}

TransformComponent::~TransformComponent()
{
}

TransformComponent::TransformComponent(const TransformComponent&) = default;
TransformComponent& TransformComponent::operator=(const TransformComponent&) = default;
TransformComponent::TransformComponent(TransformComponent&&) = default;
TransformComponent& TransformComponent::operator=(TransformComponent&&) = default;

glm::mat4 TransformComponent::GetLocalMatrix() const
{
    glm::mat4 matrix(1.0f);

    matrix = glm::translate(matrix, position_);

    const auto r = glm::radians(rotation_);
    matrix = glm::rotate(matrix, r.z, glm::vec3(0, 0, 1));
    matrix = glm::rotate(matrix, r.y, glm::vec3(0, 1, 0));
    matrix = glm::rotate(matrix, r.x, glm::vec3(1, 0, 0));

    matrix = glm::scale(matrix, scale_);

    return matrix;
}

glm::mat4 TransformComponent::GetWorldMatrix(ECSManager& ecs) 
{
    glm::mat4 local = GetLocalMatrix();

    auto next = parent;
    glm::mat4 world = local;
    for (size_t depth = 0; next != INVALID_ENTITY; ++depth) {
        if (depth >= ecs.GetSize()) return local; // cyclic hierarchy
        auto* ancestor = ecs.GetComponent<TransformComponent>(next);
        if (!ancestor) break;
        world = ancestor->GetLocalMatrix() * world;
        next = ancestor->parent;
    }
    return world;
}



void TransformComponent::Serialize(nlohmann::json& json) {
    
    json["TransformComponent"]["position"] = {
        position_.x,
        position_.y,
        position_.z
    };

    json["TransformComponent"]["rotation"] = {
        rotation_.x,
        rotation_.y,
        rotation_.z
    };

    json["TransformComponent"]["scale"] = {
        scale_.x,
        scale_.y,
        scale_.z
    };
}

void TransformComponent::Deserialize(const nlohmann::json& json, DeserializeContext& context)
{
    const auto& data = json["TransformComponent"];

    const auto& position = data["position"];
    const auto& rotation = data["rotation"];
    const auto& scale = data["scale"];

    position_.x = position[0];
    position_.y = position[1];
    position_.z = position[2];

    rotation_.x = rotation[0];
    rotation_.y = rotation[1];
    rotation_.z = rotation[2];

    scale_.x = scale[0];
    scale_.y = scale[1];
    scale_.z = scale[2];
}