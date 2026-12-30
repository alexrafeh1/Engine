#pragma once

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include "Motor/common/scene/scene.h"

namespace core_hunt {


class ArenaObject : public EntityHandle {
public:
    using EntityHandle::EntityHandle;
    std::string GetName() override { return "ArenaObject"; }
    void Init() override {}
    void Update(float) override {}
};

class Crystal : public EntityHandle {
public:
    using EntityHandle::EntityHandle;
    std::string GetName() override { return "Crystal"; }

    void Init() override { Reset(); }

    void Update(float dt) override {
        auto* t = GetComponent<TransformComponent>();
        if (!t || collected_) return;
        auto r = t->GetRotation();
        r.y = std::fmod(r.y + 90.0f * dt, 360.0f);
        t->SetRotation(r);
    }

    bool Collect() {
        auto* t = GetComponent<TransformComponent>();
        if (!t || collected_) return false;
        collected_ = true;
 
        auto p = t->GetPosition();
        p.y = -4.0f;
        t->SetPosition(p);
        return true;
    }

    bool IsCollected() const { return collected_; }

    void Reset() {
        auto* t = GetComponent<TransformComponent>();
        if (!t) return;
        if (!captured_) {
            spawn_ = t->GetPosition();
            rotation_ = t->GetRotation();
            captured_ = true;
        }
        t->SetPosition(spawn_);
        t->SetRotation(rotation_);
        collected_ = false;
    }

private:
    glm::vec3 spawn_{0.0f};
    glm::vec3 rotation_{0.0f};
    bool captured_ = false;
    bool collected_ = false;
};

class PatrolDrone : public EntityHandle {
public:
    using EntityHandle::EntityHandle;
    std::string GetName() override { return "PatrolDrone"; }

    void Init() override { Reset(); }
    void Update(float dt) override {
        auto* t = GetComponent<TransformComponent>();
        if (!t || !captured_) return;
        time_ += std::max(dt, 0.0f);
        auto p = spawn_;
        p.x = spawn_.x * std::cos(time_ * 0.85f);
        t->SetPosition(p);
    }

    void Reset() {
        auto* t = GetComponent<TransformComponent>();
        if (!t) return;
        if (!captured_) {
            spawn_ = t->GetPosition();
            captured_ = true;
        }
        time_ = 0.0f;
        t->SetPosition(spawn_);
    }

private:
    glm::vec3 spawn_{0.0f};
    float time_ = 0.0f;
    bool captured_ = false;
};


class CorePlayer : public EntityHandle {
public:
    using EntityHandle::EntityHandle;

    std::string GetName() override { return "CorePlayer"; }
    void AttachScene(Scene& scene) { scene_ = &scene; }

    void Init() override { Reset(); }

    void Update(float dt) override {
        auto* t = GetComponent<TransformComponent>();
        auto* rb = GetComponent<RigidBodyComponent>();
        auto* collider = GetComponent<ColliderComponent>();
        if (!t || !rb || !collider || !scene_) return;

        if (Input::IsKeyPressed(Key::R)) {
            Reset();
            return;
        }
        if (finished_) {
            rb->velocity = glm::vec3(0.0f);
            return;
        }


        glm::vec3 move{0.0f};
        if (Input::IsKeyDown(Key::Left))  move.x -= 1.0f;
        if (Input::IsKeyDown(Key::Right)) move.x += 1.0f;
        if (Input::IsKeyDown(Key::Up))    move.z -= 1.0f;
        if (Input::IsKeyDown(Key::Down))  move.z += 1.0f;
        if (glm::length(move) > 0.0f) {
            move = glm::normalize(move);
            t->SetRotation({0.0f, glm::degrees(std::atan2(-move.x, -move.z)), 0.0f});
        }
        rb->velocity = move * 5.2f;


        auto p = t->GetPosition();
        p.x = std::clamp(p.x, -8.25f, 8.25f);
        p.y = spawn_.y;
        p.z = std::clamp(p.z, -6.25f, 6.25f);
        t->SetPosition(p);

        immunity_ = std::max(0.0f, immunity_ - dt);

        for (auto& object : scene_->GetObjects()) {
            if (auto* drone = dynamic_cast<PatrolDrone*>(object.get())) {
                if (immunity_ <= 0.0f && Touches(*drone)) {
                    --lives_;
                    t->SetPosition(spawn_);
                    rb->velocity = glm::vec3(0.0f);
                    immunity_ = 1.25f;
                    if (lives_ == 0) finished_ = true;
                    return;
                }
            }
        }

        for (auto& object : scene_->GetObjects()) {
            if (auto* crystal = dynamic_cast<Crystal*>(object.get())) {
                if (!crystal->IsCollected() && Touches(*crystal) && crystal->Collect()) {
                    ++score_;
                    if (total_ > 0 && score_ >= total_) {
                        won_ = finished_ = true;
                        rb->velocity = glm::vec3(0.0f);
                    }
                }
            }
        }
    }


private:

    bool Touches(EntityHandle& other) {
        auto* t = GetComponent<TransformComponent>();
        auto* c = GetComponent<ColliderComponent>();
        auto* otherT = other.GetComponent<TransformComponent>();
        auto* otherC = other.GetComponent<ColliderComponent>();
        if (!t || !c || !otherT || !otherC) return false;
        return c->CheckCollision(t, c, otherT, otherC).hit;
    }

    void Reset() {
        auto* t = GetComponent<TransformComponent>();
        auto* rb = GetComponent<RigidBodyComponent>();
        if (!t || !rb || !scene_) return;
        if (!captured_) {
            spawn_ = t->GetPosition();
            rotation_ = t->GetRotation();
            captured_ = true;
        }

        t->SetPosition(spawn_);
        t->SetRotation(rotation_);
        rb->velocity = glm::vec3(0.0f);
        rb->accumulator = glm::vec3(0.0f);
        score_ = total_ = 0;
        lives_ = 3;
        immunity_ = 0.0f;
        started_ = true;
        won_ = finished_ = false;

        for (auto& object : scene_->GetObjects()) {
            if (auto* crystal = dynamic_cast<Crystal*>(object.get())) {
                crystal->Reset();
                ++total_;
            }
            if (auto* drone = dynamic_cast<PatrolDrone*>(object.get())) drone->Reset();
        }
    }


    Scene* scene_ = nullptr;
    glm::vec3 spawn_{0.0f};
    glm::vec3 rotation_{0.0f};
    bool captured_ = false;
    bool started_ = false;
    bool finished_ = false;
    bool won_ = false;
    int score_ = 0;
    int total_ = 0;
    int lives_ = 3;
    float immunity_ = 0.0f;
};

inline void Register(Scene& scene) {
    auto& factory = scene.GetEntityFactory();
    factory.Register<ArenaObject>("ArenaObject");
    factory.Register<Crystal>("Crystal");
    factory.Register<PatrolDrone>("PatrolDrone");
    factory.Register<CorePlayer>("CorePlayer");
}


inline void Configure(Scene& scene) {
    for (auto& object : scene.GetObjects())
        if (auto* player = dynamic_cast<CorePlayer*>(object.get()))
            player->AttachScene(scene);

    auto& camera = scene.GetCamera();
    camera.position = {0.0f, 24.0f, 14.0f};
    camera.yaw = -glm::half_pi<float>();
    camera.pitch = -std::atan2(24.0f, 14.0f);
    camera.forward = glm::normalize(glm::vec3(0.0f, -24.0f, -14.0f));
}

} 
