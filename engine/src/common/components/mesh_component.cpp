#include "Motor/common/components/mesh_component.h"
#include "Motor/common/manager/asset_manager.h"
#include "Motor/common/manager/ecs_manager.h"

#include <chrono>

MeshComponent::MeshComponent()
{
}

MeshComponent::~MeshComponent()
{
}

MeshComponent::MeshComponent(MeshComponent&&) = default;
MeshComponent& MeshComponent::operator=(MeshComponent&&) = default;

void MeshComponent::Serialize(nlohmann::json& json) {
    if (IsValid()) {
        json["MeshComponent"]["Model"] = model_.get().get()->path;
    } else if (!requested_path_.empty()) {
        json["MeshComponent"]["Model"] = requested_path_;
    }
}

void MeshComponent::Deserialize(const nlohmann::json& json, struct DeserializeContext& context) {
    const auto& data = json["MeshComponent"];
    std::string path = data["Model"];

    SetModel(context.assetManager.Get<Model>(path), path);
}