#ifndef __RIGID_BODY_COMPONENT_H__
#define __RIGID_BODY_COMPONENT_H__ 1


#include "../deps/glm/glm.hpp"


enum class BodyType
{
    Static,
    Dynamic,
    Kinematic
};

class RigidBodyComponent{

public:
    BodyType type = BodyType::Dynamic;


    void AddForce(glm::vec3 Force);


    float mass = 1.0f;
    glm::vec3 accumulator;
    glm::vec3 position;
    glm::vec3 velocity;



    bool useGravity = true;

    float friction = 0.5f;
    float restitution = 0.0f;
};



#endif // !__RIGID_BODY_COMPONENT_H__


