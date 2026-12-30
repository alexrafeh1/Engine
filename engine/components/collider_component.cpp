#include "Motor/common/components/collider_component.h"
#include "Motor/common/components/transform_component.h"
#include "Motor/common/components/rigid_body_component.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>


CollisionInfo CheckBoxBox(
    const glm::vec3& centerA,
    const glm::vec3& halfA,
    const glm::vec3& centerB,
    const glm::vec3& halfB
) {

    CollisionInfo result;
    glm::vec3 difference = centerB - centerA;
    glm::vec3 overlap = halfA + halfB - glm::abs(difference);

    if (overlap.x <= 0.0f || overlap.y <= 0.0f || overlap.z <= 0.0f)
        return result;

    result.hit = true;
    if (overlap.x < overlap.y && overlap.x < overlap.z) {
        result.normal = { difference.x >= 0.0f ? 1.0f : -1.0f, 0.0f, 0.0f };
        result.penetration = overlap.x;
    }else if (overlap.y < overlap.z) {
        result.normal = { 0.0f, difference.y >= 0.0f ? 1.0f : -1.0f, 0.0f };
        result.penetration = overlap.y;
    }else {
        result.normal = { 0.0f, 0.0f, difference.z >= 0.0f ? 1.0f : -1.0f };
        result.penetration = overlap.z;
    }

    return result;
}

CollisionInfo CheckSphereSphere(
    const glm::vec3& centerA,
    float radiusA,
    const glm::vec3& centerB,
    float radiusB
) {

    CollisionInfo result;

    glm::vec3 difference = centerB - centerA;
    float distanceSquared = glm::dot(difference, difference);
    float radiusSum = radiusA + radiusB;

    if (distanceSquared >= radiusSum * radiusSum)
        return result;

    float distance = glm::sqrt(distanceSquared);
    result.hit = true;

    if (distance > 0.0001f) {
        result.normal = difference / distance;
    }else {
        result.normal = glm::vec3(1.0f, 0.0f, 0.0f);
    }

    result.penetration = radiusSum - distance;

    return result;
}


CollisionInfo CheckBoxSphere(
    const glm::vec3& boxCenter,
    const glm::vec3& halfExtent,
    const glm::vec3& sphereCenter,
    float radius
) {
    CollisionInfo result;

    glm::vec3 closestPoint = glm::clamp(
        sphereCenter,
        boxCenter - halfExtent,
        boxCenter + halfExtent
    );

    glm::vec3 difference = sphereCenter - closestPoint;
    float distanceSquared = glm::dot(difference, difference);

    if (distanceSquared >= radius * radius)
        return result;

    float distance = glm::sqrt(distanceSquared);
    result.hit = true;

    if (distance > 0.0001f) {
        result.normal = difference / distance;
        result.penetration = radius - distance;
    }
    else {
        glm::vec3 local = sphereCenter - boxCenter;
        glm::vec3 faceDistance = halfExtent - glm::abs(local);
        if (faceDistance.x < faceDistance.y && faceDistance.x < faceDistance.z) {
            result.normal = { local.x >= 0.0f ? 1.0f : -1.0f, 0.0f, 0.0f };
            result.penetration = radius + faceDistance.x;
        }
        else if (faceDistance.y < faceDistance.z) {
            result.normal = { 0.0f, local.y >= 0.0f ? 1.0f : -1.0f, 0.0f };
            result.penetration = radius + faceDistance.y;
        }
        else {
            result.normal = { 0.0f, 0.0f, local.z >= 0.0f ? 1.0f : -1.0f };
            result.penetration = radius + faceDistance.z;
        }
    }


    return result;
}


CollisionInfo ColliderComponent::CheckCollision(
     TransformComponent* tA,
     ColliderComponent* cA,
     TransformComponent* tB,
     ColliderComponent* cB
) {

    CollisionInfo result;
    if (!tA || !tB || !cA || !cB)

        return result;

    glm::mat4 modelA = glm::translate(glm::mat4(1.0f), tA->GetPosition()) *
        glm::toMat4(glm::quat(glm::radians(tA->GetRotation())));

    glm::mat4 modelB = glm::translate(glm::mat4(1.0f), tB->GetPosition()) *
        glm::toMat4(glm::quat(glm::radians(tB->GetRotation())));

    glm::vec3 centerA = glm::vec3(modelA * glm::vec4(cA->offset, 1.0f));
    glm::vec3 centerB = glm::vec3(modelB * glm::vec4(cB->offset, 1.0f));


    if (cA->type == ColliderType::Box && cB->type == ColliderType::Box) {
        return CheckBoxBox(centerA, cA->halfExtent, centerB, cB->halfExtent);
    }
    if (cA->type == ColliderType::Sphere && cB->type == ColliderType::Sphere) {
        return CheckSphereSphere(centerA, cA->radius, centerB, cB->radius);
    }
    if (cA->type == ColliderType::Box && cB->type == ColliderType::Sphere) {
        return CheckBoxSphere(centerA, cA->halfExtent, centerB, cB->radius);
    }
    if (cA->type == ColliderType::Sphere && cB->type == ColliderType::Box) {
        result = CheckBoxSphere(centerB, cB->halfExtent, centerA, cA->radius);
        result.normal = -result.normal;
        return result;
    }

    return result;
}

float GetInverseMass(const RigidBodyComponent* rb) {
    if (!rb || rb->type != BodyType::Dynamic || rb->mass <= 0.0f)
        return 0.0f;
    return 1.0f / rb->mass;
}

glm::vec3 GetVelocity(const RigidBodyComponent* rb) {
    return rb ? rb->velocity : glm::vec3(0.0f);
}

void ColliderComponent::ResolveCollision(
    TransformComponent* tA,
    RigidBodyComponent* rbA,
    TransformComponent* tB,
    RigidBodyComponent* rbB,
    const CollisionInfo& contact
) {

    if (!tA || !tB || !contact.hit)
        return;

    float invMassA = GetInverseMass(rbA);
    float invMassB = GetInverseMass(rbB);
    float totalInvMass = invMassA + invMassB;
    if (totalInvMass <= 0.0f)
        return;

    constexpr float percent = 0.8f;
    constexpr float slop = 0.001f;
    float correctionMagnitude =glm::max(contact.penetration - slop, 0.0f) * percent / totalInvMass;


    glm::vec3 correction = contact.normal * correctionMagnitude;
    tA->SetPosition(tA->GetPosition() - correction * invMassA);
    tB->SetPosition(tB->GetPosition() + correction * invMassB);



    glm::vec3 velocityA = GetVelocity(rbA);
    glm::vec3 velocityB = GetVelocity(rbB);
    glm::vec3 relativeVelocity = velocityB - velocityA;
    float velocityAlongNormal = glm::dot(relativeVelocity, contact.normal);

    if (velocityAlongNormal > 0.0f)
        return;

    float restitution = 0.0f;
    if (rbA && rbB)
        restitution = glm::min(rbA->restitution, rbB->restitution);
    else if (rbA)
        restitution = rbA->restitution;
    else if (rbB)
        restitution = rbB->restitution;


    float impulseMagnitude = -(1.0f + restitution) * velocityAlongNormal / totalInvMass;
    glm::vec3 impulse = contact.normal * impulseMagnitude;

    if (rbA && invMassA > 0.0f)
        rbA->velocity -= impulse * invMassA;

    if (rbB && invMassB > 0.0f)
        rbB->velocity += impulse * invMassB;

    velocityA = GetVelocity(rbA);
    velocityB = GetVelocity(rbB);

    relativeVelocity = velocityB - velocityA;
    glm::vec3 tangent = relativeVelocity - glm::dot(relativeVelocity, contact.normal) * contact.normal;
    float tangentLength = glm::length(tangent);

    if (tangentLength <= 0.0001f)
        return;

    tangent /= tangentLength;
    float frictionMagnitude = -glm::dot(relativeVelocity, tangent) / totalInvMass;
    float frictionA = rbA ? rbA->friction : 0.5f;
    float frictionB = rbB ? rbB->friction : 0.5f;
    float friction = glm::sqrt(frictionA * frictionB);
    float maxFriction = impulseMagnitude * friction;
    frictionMagnitude = glm::clamp(frictionMagnitude, -maxFriction, maxFriction);

    glm::vec3 frictionImpulse = tangent * frictionMagnitude;
    if (rbA && invMassA > 0.0f)
        rbA->velocity -= frictionImpulse * invMassA;

    if (rbB && invMassB > 0.0f)
        rbB->velocity += frictionImpulse * invMassB;
}
void ColliderComponent::Serialize(nlohmann::json& json) {
    auto& data = json["ColliderComponent"];
    data["type"] = type;
    data["radius"] = radius;
    data["isTrigger"] = isTrigger;
    data["halfExtent"] = {halfExtent.x, halfExtent.y, halfExtent.z};
    data["size"] = {size.x, size.y, size.z};
    data["offset"] = {offset.x, offset.y, offset.z};
}

void ColliderComponent::Deserialize(const nlohmann::json& json, DeserializeContext&) {
    const auto& data = json.at("ColliderComponent");
    if (!data.is_object()) return;
    type = data.value("type", type);
    radius = data.value("radius", radius);
    isTrigger = data.value("isTrigger", isTrigger);
    if (data.contains("halfExtent")) {
        const auto& v = data.at("halfExtent");
        halfExtent = glm::vec3(v.at(0).get<float>(), v.at(1).get<float>(), v.at(2).get<float>());
    }
    if (data.contains("size")) {
        const auto& v = data.at("size");
        size = glm::vec3(v.at(0).get<float>(), v.at(1).get<float>(), v.at(2).get<float>());
    }
    if (data.contains("offset")) {
        const auto& v = data.at("offset");
        offset = glm::vec3(v.at(0).get<float>(), v.at(1).get<float>(), v.at(2).get<float>());
    }
}
