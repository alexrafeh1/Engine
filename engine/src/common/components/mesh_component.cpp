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

MeshComponent::MeshComponent(MeshComponent&& other):
model_(std::move(other.model_))
{
}

MeshComponent& MeshComponent::operator=(MeshComponent&& other)
{
	model_ = std::move(other.model_);
	return *this;
}



void MeshComponent::Serialize(nlohmann::json& json) {
    if (IsValid()) {
        json["MeshComponent"]["Model"] = model_.get().get()->path;
    }
}

void MeshComponent::Deserialize(const nlohmann::json& json, struct DeserializeContext& context) {
    const auto& data = json["MeshComponent"];
    std::string path = data["Model"];

    model_ = context.assetManager.Get<Model>(path);
}