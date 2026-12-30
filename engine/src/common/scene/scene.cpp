#include "Motor/common/scene/scene.h"
#include "Motor/common/renderer/shadow_renderer.h"
#include "Motor/common/renderer/particle_renderer.h"
#include "Motor/common/renderer/forward_deferred_renderer.h"

#include "Motor/common/loaders/mesh_loader.h"

#include <filesystem>
#include <fstream>
#include <glm/gtx/quaternion.hpp>

namespace fs = std::filesystem;

Scene::Scene(GLFWwindow* window)
	: job_system_(std::clamp(std::thread::hardware_concurrency(), 2u, 5u) - 1, window),asset_manager_(job_system_){
}

void Scene::Start() {

	program_manager_.loadProgram("P_Forward", "../data/shaders/forward_vertex.vs", "../data/shaders/forward_fragment.fs");

	program_manager_.loadProgram("P_Shadow", "../data/shaders/shadow_vertex.vs", "../data/shaders/shadow_fragment.fs");
	program_manager_.loadProgram("P_Buffer", "../data/shaders/g_buffer_vertex.vs", "../data/shaders/g_buffer_fragment.fs");
	program_manager_.loadProgram("P_Light", "../data/shaders/deffered_light_vertex.vs", "../data/shaders/deffered_light_fragment.fs");
	program_manager_.loadProgram("P_Particles", "../data/shaders/particle_vertex.vs", "../data/shaders/particle_fragment.fs");

	program_manager_.loadProgram("P_SSR", "../data/shaders/ssr_vertex.vs", "../data/shaders/ssr_fragment.fs");

	program_manager_.loadProgram("P_Ray", "../data/shaders/ray_marching_vertex.vs", "../data/shaders/ray_marching_fragment.fs");


	ecs_.AddComponentType<TransformComponent>("TransformComponent");
	ecs_.AddComponentType<MaterialComponent>("MaterialComponent");
	ecs_.AddComponentType<MeshComponent>("MeshComponent");
	ecs_.AddComponentType<LightComponent>("LightComponent");
	ecs_.AddComponentType<RigidBodyComponent>("RigidBodyComponent");
	ecs_.AddComponentType<ColliderComponent>("ColliderComponent");
	ecs_.AddComponentType<CameraComponent>("CameraComponent");
	ecs_.AddComponentType<PostProcessComponent>("PostProcess");
	ecs_.AddComponentType<ParticleComponent>("ParticleComponent");


	view_port_.Create(1024, 1024, FramebufferTextureType::ViewPort);

	render_.Add(std::make_unique<ForwardDeferredRendering>(program_manager_.Get("P_Buffer"), program_manager_.Get("P_Light"), program_manager_.Get("P_Forward"), program_manager_.Get("P_Shadow")));
	render_.Add(std::make_unique<ParticleRenderer>(program_manager_.Get("P_Particles")));


	std::string main_directory = "../data/";

	asset_manager_.Register<Texture>(Texture::LoadTexture);
	asset_manager_.Register<Model>(MeshLoader::LoadModel);

	asset_manager_.LoadDirectory(main_directory);

	e_factory_.Register<Player>("Player");

	Deserialize();

	scene_state_ = SceneState::Edit;
}


void Scene::Serialize()
{
	nlohmann::json json;

	json["entities"] = nlohmann::json::array();

	for (auto& e : entities_) {

		if (e->GetId() == SIZE_MAX) continue;
		nlohmann::json entityJson;

		entityJson["type"] = e->GetName();
		entityJson["UUID"] = ecs_.GetUUID(e->GetId());

		ecs_.SerializeComponents(entityJson, e->GetId());

		json["entities"].push_back(entityJson);
	}

	std::ofstream file("../data/saves/scene.json");

	if (file.is_open()) {
		file << json.dump(4);
	}
}


void Scene::Deserialize(){
		
	std::ifstream file("../data/saves/scene.json");

		if (!file.is_open())
			return;

		nlohmann::json json;
		
		try
		{
			file >> json;
		}
		catch (const nlohmann::json::parse_error&)
		{
			return;
		}

		for (const auto& entityJson : json["entities"]) {

			std::string type = entityJson.at("type");
			UUID id = entityJson.at("UUID");
			
			if (id.empty() || ecs_.GetEntityByUUID(id) != SIZE_MAX) id = GenerateUUID();
			EntityHandle* entity = CreateObjectWithUUID(type, id);
			if (!entity) continue;

			DeserializeContext context{
				.assetManager = asset_manager_,
				.ecs = ecs_,
			};

			ecs_.DeserializeComponents(entityJson, entity->GetId(), context);
		}
}



void Scene::Update(float dt) {
	
	
	if (Input::IsKeyPressed(Key::F4)) {
		Serialize();
	}

	camera.Update(dt, view_port_.GetWidth(), view_port_.GetHeight());
	mesh_system_.Update(ecs_.GetContainer<MeshComponent>());


	if (scene_state_ == SceneState::Edit) {
		inisialize_scene_ = true;
	}


	if (scene_state_ != SceneState::Playing) return;

	if (inisialize_scene_) {
		for (auto& e : entities_) {
			e->Init();
		}
		particle_system_.Init(ecs_.GetContainer<ParticleComponent>());
		inisialize_scene_ = false;
	}


	phy_system_.Update(ecs_, dt);
	particle_system_.Update(ecs_.GetContainer<ParticleComponent>(), dt);

	for (auto& e : entities_) {
		e->Update(dt);
	}
	std::erase_if(entities_, [](const auto& e) { return e->GetId() == SIZE_MAX; });

}


Framebuffer& Scene::Render() {

	glm::mat4 view;
	glm::mat4 proj;

	glm::vec3 pos;



	float aspect = static_cast<float>(view_port_.GetWidth()) / static_cast<float>(view_port_.GetHeight());

	if (scene_state_ != SceneState::Playing) {
		view = camera.GetViewMatrix();
		proj = camera.GetProjectionMatrix(aspect);
		pos = camera.position;
	}else{
		size_t cameraEntity = scene_settings_.mainCamera;

		auto* cameraComponent = ecs_.GetComponent<CameraComponent>(cameraEntity);
		auto* transform = ecs_.GetComponent<TransformComponent>(cameraEntity);

		if (cameraComponent && transform) {
			glm::vec3 position = transform->GetPosition();

			glm::quat rotation = glm::quat(
				glm::radians(transform->GetRotation())
			);

			glm::vec3 forward = rotation * glm::vec3(0, 0, -1);
			glm::vec3 up = rotation * glm::vec3(0, 1, 0);

			view = glm::lookAt(position, position + forward, up);
			proj = cameraComponent->GetProjectionMatrix(aspect);
			pos = transform->GetPosition();
		}
		else {
			view = camera.GetViewMatrix();
			proj = camera.GetProjectionMatrix(aspect);
			pos = camera.position;
		}
	}

	RenderContex context{
			.ecs = &ecs_,
			.proj = proj,
			.view = view,
			.cam_pos = pos,
			.final_viewport = view_port_,
	};

	view_port_.Bind();
	glViewport(0, 0, view_port_.GetWidth(), view_port_.GetHeight());
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);
	glDepthMask(GL_TRUE);
	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);
	glDisable(GL_BLEND);

	render_.Render(context);
	view_port_.Unbind();

	return view_port_;
}



