#ifndef __SCENE_H__
#define __SCENE_H__ 1

#include "Motor/common/manager/ecs_manager.h"
#include "Motor/common/manager/render_manager.h"
#include "Motor/common/manager/program_manager.h"
#include "Motor/common/manager/physics_manager.h"
#include "Motor/common/manager/asset_manager.h"


#include "Motor/common/system/physics_system.h"

#include "Motor/common/components/camera_component.h"
#include "Motor/common/components/transform_component.h"
#include "Motor/common/components/mesh_component.h"
#include "Motor/common/components/material_component.h"
#include "Motor/common/components/light_component.h"
#include "Motor/common/components/post_process_component.h"
#include "Motor/common/components/collider_component.h"
#include "Motor/common/components/rigid_body_component.h"

#include "Motor/common/dev/job_system.h"
#include "Motor/common/input/input.h"
#include "Motor/common/dev/camera.h"

#include "Motor/common/factory/entity_factory.h"


class Player : public EntityHandle {
public:

    Player(ECSManager& ecs) : EntityHandle(ecs) {

    }

    Player(ECSManager& ecs,size_t id) : EntityHandle(ecs,id) {

    }

    virtual std::string GetName() override {
        return "Player";
    }


    virtual void Init() override {
    
    }

    virtual void Update(float dt) override {
        Jump();

        DetectCol();
    }

    void DetectCol() {
        ColliderComponent * col = GetComponent<ColliderComponent>();
        if (!col)return;

        if (col->isTrigger)
            Destroy();
    }

    void Jump() {
        RigidBodyComponent* rb = GetComponent<RigidBodyComponent>();

        if (!rb)return;

            if (Input::IsKeyPressed(Key::Space)) {
                rb->AddForce({ 0.0f,100.0f,0.0f });
            }
    }
};


class Scene
{
public:
    explicit Scene(GLFWwindow* window);

    void Start();
    void Update(float dt);

    
    Framebuffer& Render();

    ECSManager& GetECS()
    {
        return ecs_;
    }
 

    size_t CreateObject(const std::string& name) {
        entities_.push_back(std::move(e_factory_.Create(name, ecs_)));
        entities_.back()->Init();
        return entities_.back()->GetId();
    }

    size_t CreateObjectWithId(const std::string& name,size_t id) {
        ecs_.AddEntity();
        entities_.push_back(std::move(e_factory_.Create(name, ecs_,id)));
        entities_.back()->Init();
        return entities_.back()->GetId();
    }

    void RemoveEntity(size_t id)
    {
        auto it = std::find_if(
            entities_.begin(),
            entities_.end(),
            [id](const auto& entity)
            {
                return entity->GetId() == id;
            }
        );

        if (it != entities_.end())
            entities_.erase(it);

    }


    AssetManager& GetAssetManager() {
        return asset_manager_;
    }

    std::vector<std::unique_ptr<EntityHandle>>& GetObjects() {
        return entities_;
    }

    size_t GetObjectSize() {
        return entities_.size();
    }

    EntityFactory& GetEntityFactory()
    {
        return e_factory_;
    }

    void Serialize();
    void Deserialize();

    void SetPause(bool pause) {
        pause_ = pause;
    }

    Camera& GetCamera() {
        return camera;
    }


private:
    EntityFactory e_factory_;
    ECSManager ecs_;
    RenderManager render_;
    AssetManager asset_manager_;
    ProgramManager program_manager_;
    PhysicsSystem phy_system_;
    JobSystem job_system_;
    Camera camera;
    Framebuffer view_port_;
    std::vector<std::unique_ptr<EntityHandle>> entities_;

    bool pause_ = true;
};

#endif // !__SCENE_H__
