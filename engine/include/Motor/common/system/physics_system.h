#ifndef __PHYSICS_SYSTEM_H__
#define __PHYSICS_SYSTEM_H__ 1

#include "Motor/common/manager/ecs_manager.h"
#include "Motor/common/components/rigid_body_component.h"
#include "Motor/common/components/transform_component.h"
#include "Motor/common/components/collider_component.h"


#include "../deps/glm/glm.hpp"



class PhysicsSystem {
public:

public:

	void Update(ECSManager& ecs, float dt);
	void Integrate(RigidBodyComponent* rb, TransformComponent* transform, float dt);

	void CollisionSystem(ECSManager& ecs);

private:
	glm::vec3 gravity{ 0.0f,-9.8f,0.0f };

};


#endif