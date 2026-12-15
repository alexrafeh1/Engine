#include "Motor/common/components/rigid_body_component.h"

void RigidBodyComponent::AddForce(glm::vec3 Force){
	accumulator += Force / mass;
}


