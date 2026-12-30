#include "Motor/common/components/rigid_body_component.h"

void RigidBodyComponent::AddForce(glm::vec3 Force){
	accumulator += Force;
}



void RigidBodyComponent::Serialize(nlohmann::json& json) {
    auto& data = json["RigidBodyComponent"];
    data["type"] = type;
    data["mass"] = mass;
    data["useGravity"] = useGravity;
    data["friction"] = friction;
    data["restitution"] = restitution;
    data["velocity"] = {velocity.x, velocity.y, velocity.z};
}

void RigidBodyComponent::Deserialize(const nlohmann::json& json, DeserializeContext&) {
    const auto& data = json.at("RigidBodyComponent");
    if (!data.is_object()) return;
    type = data.value("type", type);
    mass = data.value("mass", mass);
    useGravity = data.value("useGravity", useGravity);
    friction = data.value("friction", friction);
    restitution = data.value("restitution", restitution);
    if (data.contains("velocity")) {
        const auto& v = data.at("velocity");
        velocity = glm::vec3(v.at(0).get<float>(), v.at(1).get<float>(), v.at(2).get<float>());
    }
}
