#include "Motor/common/system/physics_system.h"



void PhysicsSystem::Update(ECSManager::Container<RigidBodyComponent> rb, ECSManager::Container<ColliderComponent> collider,ECSManager::Container<TransformComponent> tr, float dt){

    auto begin_rb = rb.begin();
    auto begin_tr = tr.begin();
    for (; begin_rb != rb.end() && begin_tr != tr.end();++begin_rb, ++begin_tr){
        if (!*begin_rb || !*begin_tr)
            continue;

        RigidBodyComponent* rigid_body = *begin_rb;
        TransformComponent* transform = *begin_tr;

        if (rigid_body->type == BodyType::Static)
            continue;

         rigid_body->accumulator += gravity;

        // Gravity
        if (rigid_body->useGravity)
        {
            rigid_body->velocity += rigid_body->accumulator * dt;
            rigid_body->position += rigid_body->velocity * dt;
        }

        transform->SetPosition(rigid_body->position);
        rigid_body->accumulator = glm::vec3(0.0f);
    }

    CollisionSystem(collider, rb, tr);

}



bool PhysicsSystem::CollisionResult(TransformComponent* tA, ColliderComponent* cA,TransformComponent* tB, ColliderComponent* cB)
{
    if (!tA || !tB || !cA || !cB)
        return false;

    glm::vec3 aMin = tA->GetPosition() - cA->size;
    glm::vec3 aMax = tA->GetPosition() + cA->size;
    glm::vec3 bMin = tB->GetPosition() - cB->size;
    glm::vec3 bMax = tB->GetPosition() + cB->size;

    return  (aMax.x > bMin.x && aMin.x < bMax.x) &&
            (aMax.y > bMin.y && aMin.y < bMax.y) &&
            (aMax.z > bMin.z && aMin.z < bMax.z);
}

void PhysicsSystem::CollisionSystem(ECSManager::Container<ColliderComponent> collider, ECSManager::Container<RigidBodyComponent> rb,ECSManager::Container<TransformComponent> tr){
    auto tA = tr.begin();
    auto cA = collider.begin();
    auto rA = rb.begin();


    for (; tA != tr.end() && cA != collider.end() && rA != rb.end(); ++tA, ++cA,++rA)
    {
        if (!(*tA) || !(*cA) || !(*rA))
            continue;

        /*(*cA)->isColliding = false;*/

        auto tB = tA;
        auto cB = cA;
        auto rB = rA;


        ++tB;
        ++cB;
        ++rB;

        for (; tB != tr.end() && cB != collider.end() && rB != rb.end(); ++tB, ++cB,++rB)
        {
            if (!(*tB) || !(*cB) || !(*rB))
                continue;

            if (CollisionResult(*tA, *cA, *tB, *cB))
            {
               /* (*cA)->isColliding = true;
                (*cB)->isColliding = true;*/

                ResolveCollision(*tA, *cA, *rA, *tB, *cB, *rB);
              
            }
        }
    }
}

void PhysicsSystem::ResolveCollision(TransformComponent* tA,ColliderComponent* cA,RigidBodyComponent* rbA,TransformComponent* tB,ColliderComponent* cB,RigidBodyComponent* rbB)
{
    if (!tA || !tB || !cA || !cB)
        return;

    glm::vec3 centerA = tA->GetPosition() + cA->offset;
    glm::vec3 centerB = tB->GetPosition() + cB->offset;

    glm::vec3 aMin = centerA - cA->size;
    glm::vec3 aMax = centerA + cA->size;

    glm::vec3 bMin = centerB - cB->size;
    glm::vec3 bMax = centerB + cB->size;

    glm::vec3 overlap;

    overlap.x = glm::min(aMax.x, bMax.x) - glm::max(aMin.x, bMin.x);

    overlap.y = glm::min(aMax.y, bMax.y) - glm::max(aMin.y, bMin.y);

    overlap.z = glm::min(aMax.z, bMax.z) - glm::max(aMin.z, bMin.z);

    if (overlap.x <= 0.0f ||
        overlap.y <= 0.0f ||
        overlap.z <= 0.0f)
        return;

    glm::vec3 direction = centerB - centerA;
    glm::vec3 normal(0.0f);

    if (overlap.x < overlap.y && overlap.x < overlap.z)
        normal.x = direction.x < 0.0f ? -1.0f : 1.0f;
    else if (overlap.y < overlap.z)
        normal.y = direction.y < 0.0f ? -1.0f : 1.0f;
    else
        normal.z = direction.z < 0.0f ? -1.0f : 1.0f;

    float penetration = glm::min(
        overlap.x,
        glm::min(overlap.y, overlap.z)
    );

    float invMassA = 0.0f;
    float invMassB = 0.0f;

    if (rbA && rbA->type != BodyType::Static && rbA->mass > 0.0f)
        invMassA = 1.0f / rbA->mass;

    if (rbB && rbB->type != BodyType::Static && rbB->mass > 0.0f)
        invMassB = 1.0f / rbB->mass;

    float totalInvMass = invMassA + invMassB;

    if (totalInvMass <= 0.0f)
        return;

    glm::vec3 correction = normal * (penetration / totalInvMass);

    if (invMassA > 0.0f)
    {
        tA->SetPosition( tA->GetPosition() - correction * invMassA);

        rbA->position = tA->GetPosition();
    }

    if (invMassB > 0.0f)
    {
        tB->SetPosition(
            tB->GetPosition() + correction * invMassB
        );

        rbB->position = tB->GetPosition();
    }

    glm::vec3 velocityA = rbA ? rbA->velocity : glm::vec3(0.0f);
    glm::vec3 velocityB = rbB ? rbB->velocity : glm::vec3(0.0f);

    glm::vec3 relativeVelocity = velocityB - velocityA;

    float velocityAlongNormal =
        glm::dot(relativeVelocity, normal);

    if (velocityAlongNormal > 0.0f)
        return;

    float restitution = 0.0f;

    if (rbA && rbB)
        restitution = glm::min(rbA->restitution, rbB->restitution);
    else if (rbA)
        restitution = rbA->restitution;
    else if (rbB)
        restitution = rbB->restitution;

    float impulseMagnitude =-(1.0f + restitution) * velocityAlongNormal / totalInvMass;

    glm::vec3 impulse = impulseMagnitude * normal;

    if (rbA && invMassA > 0.0f)
        rbA->velocity -= impulse * invMassA;

    if (rbB && invMassB > 0.0f)
        rbB->velocity += impulse * invMassB;
}

