#include "Motor/common/system/physics_system.h"




  void PhysicsSystem::Update(ECSManager& ecs, float dt) {

        if (dt <= 0.0f) return;
        size_t entityCount = ecs.GetSize();
        for (size_t i = 0; i < entityCount; ++i) {
            auto* rb = ecs.GetComponent<RigidBodyComponent>(i);
            auto* transform = ecs.GetComponent<TransformComponent>(i);
            if (!rb || !transform) continue;
            Integrate(rb, transform, dt);
        }
        CollisionSystem(ecs);
}



  void PhysicsSystem::Integrate(RigidBodyComponent* rb, TransformComponent* transform, float dt) {
      if (!rb || !transform) return;

      if (rb->type == BodyType::Static) {
          rb->accumulator = glm::vec3(0.0f);
          return;
      }

      if (rb->type == BodyType::Kinematic) {
          transform->SetPosition(transform->GetPosition() + rb->velocity * dt);
          rb->accumulator = glm::vec3(0.0f);
          return;
      }

      if (rb->mass <= 0.0f) {
          rb->accumulator = glm::vec3(0.0f);
          return;
      }

      glm::vec3 acceleration = rb->accumulator / rb->mass;
      if (rb->useGravity)
          acceleration += gravity;

      rb->velocity += acceleration * dt;
      transform->SetPosition(transform->GetPosition() + rb->velocity * dt);
      rb->accumulator = glm::vec3(0.0f);
  }


void PhysicsSystem::CollisionSystem(ECSManager& ecs) {

    size_t entityCount = ecs.GetSize();

    for (size_t i = 0; i < entityCount; ++i) {

        auto* tA = ecs.GetComponent<TransformComponent>(i);
        auto* cA = ecs.GetComponent<ColliderComponent>(i);

        if (!tA || !cA) continue;

        auto* rbA = ecs.GetComponent<RigidBodyComponent>(i);

        for (size_t j = i + 1; j < entityCount; ++j) {
            auto* tB = ecs.GetComponent<TransformComponent>(j);
            auto* cB = ecs.GetComponent<ColliderComponent>(j);

            if (!tB || !cB) continue;

            auto* rbB = ecs.GetComponent<RigidBodyComponent>(j);
            CollisionInfo contact = cA->CheckCollision(tA, cA, tB, cB);

            if (!contact.hit) continue;
            if (cA->isTrigger || cB->isTrigger) {
                // Aquí puedes registrar un evento de trigger.
                continue;
            }

            cA->ResolveCollision(tA, rbA, tB, rbB, contact);
        }
    }
}

