#ifndef __RIGID_BODY_COMPONENT_H__
#define __RIGID_BODY_COMPONENT_H__ 1


#include "../deps/glm/glm.hpp"
#include <nlohmann/json.hpp>


enum class BodyType
{
    Static,
    Dynamic,
    Kinematic
};

class RigidBodyComponent{

public:
    void Serialize(nlohmann::json& json);
    void Deserialize(const nlohmann::json& json, struct DeserializeContext& context);
    BodyType type = BodyType::Dynamic;


    void AddForce(glm::vec3 Force);


    float mass = 1.0f;
    glm::vec3 accumulator{0.f};
    glm::vec3 position{0.f};
    glm::vec3 velocity{0.f};



    bool useGravity = true;

    float friction = 0.5f;
    float restitution = 0.0f;
};



#endif // !__RIGID_BODY_COMPONENT_H__


