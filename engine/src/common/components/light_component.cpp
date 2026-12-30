#include "Motor/common/components/light_component.h"

void LightComponent::Serialize(nlohmann::json& json) {
    auto& data = json["LightComponent"];
    data["type_"] = type_;
    data["intensity"] = intensity;
    data["inerCutoff"] = inerCutoff;
    data["outerCutoff"] = outerCutoff;
    data["radius"] = radius;
    data["cast_shadows"] = cast_shadows;
    data["shadow_distance"] = shadow_distance;
    data["shadow_softness"] = shadow_softness;
    data["shadow_bias"] = shadow_bias;
    data["direction"] = {direction.x, direction.y, direction.z};
    data["color"] = {color.x, color.y, color.z};
}

void LightComponent::Deserialize(const nlohmann::json& json, DeserializeContext&) {
    const auto& data = json.at("LightComponent");
    if (!data.is_object()) return;
    type_ = data.value("type_", type_);
    intensity = data.value("intensity", intensity);
    inerCutoff = data.value("inerCutoff", inerCutoff);
    outerCutoff = data.value("outerCutoff", outerCutoff);
    radius = data.value("radius", radius);
    cast_shadows = data.value("cast_shadows", cast_shadows);
    shadow_distance = glm::clamp(data.value("shadow_distance", shadow_distance), 1.0f, 500.0f);
    shadow_softness = glm::clamp(data.value("shadow_softness", shadow_softness), 0.0f, 3.0f);
    shadow_bias = glm::clamp(data.value("shadow_bias", shadow_bias), 0.0f, 4.0f);
    if (data.contains("direction")) {
        const auto& v = data.at("direction");
        direction = glm::vec3(v.at(0).get<float>(), v.at(1).get<float>(), v.at(2).get<float>());
    }
    if (data.contains("color")) {
        const auto& v = data.at("color");
        color = glm::vec3(v.at(0).get<float>(), v.at(1).get<float>(), v.at(2).get<float>());
    }
}
