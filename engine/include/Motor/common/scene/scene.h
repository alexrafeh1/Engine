#ifndef __SCENE_H__
#define __SCENE_H__ 1

#include "Motor/common/manager/ecs_manager.h"
#include "Motor/common/manager/render_manager.h"
#include "Motor/common/manager/program_manager.h"
#include "Motor/common/manager/physics_manager.h"
#include "Motor/common/manager/asset_manager.h"


#include "Motor/common/system/physics_system.h"
#include "Motor/common/system/particle_system.h"
#include "Motor/common/system/mesh_system.h"



#include "Motor/common/components/camera_component.h"
#include "Motor/common/components/transform_component.h"
#include "Motor/common/components/mesh_component.h"
#include "Motor/common/components/material_component.h"
#include "Motor/common/components/light_component.h"
#include "Motor/common/components/post_process_component.h"
#include "Motor/common/components/collider_component.h"
#include "Motor/common/components/rigid_body_component.h"
#include "Motor/common/components/particle_component.h"



#include "Motor/common/dev/job_system.h"
#include "Motor/common/input/input.h"
#include "Motor/common/dev/camera.h"

#include "Motor/common/factory/entity_factory.h"


enum class SceneState
{
    Edit,
    Playing,
    Paused
};

class SceneSettings
{
public:
    size_t mainCamera = 0;
    size_t playerEntity = 0;
    glm::vec3 gravity = { 0.0f, -9.81f, 0.0f };
};

class Player : public EntityHandle {
public:

    Player(ECSManager& ecs) : EntityHandle(ecs) {

    }

    Player(ECSManager& ecs,UUID id) : EntityHandle(ecs,id) {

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
 

    EntityHandle* CreateObject(const std::string& name) {
        entities_.push_back(std::move(e_factory_.Create(name, ecs_)));
        return entities_.back().get();
    }

    EntityHandle* CreateObjectWithUUID(const std::string& name,UUID id) {
        entities_.push_back(std::move(e_factory_.Create(name, ecs_,id)));
        return entities_.back().get();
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

    void SetSceneState(SceneState state) {
        scene_state_ = state;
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
    ParticleSystem particle_system_;
    MeshSystem mesh_system_;
    JobSystem job_system_;
    Camera camera;
    Framebuffer view_port_;
    SceneState scene_state_;
    SceneSettings scene_settings_;
    std::vector<std::unique_ptr<EntityHandle>> entities_;
    bool inisialize_scene_ = true;
};

#endif // !__SCENE_H__
