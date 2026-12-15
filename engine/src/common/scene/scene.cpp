#include "Motor/common/scene/scene.h"
#include "Motor/common/renderer/forward_renderer.h"
#include "Motor/common/renderer/shadow_renderer.h"
#include "Motor/common/renderer/deferred_renderer.h"
#include "Motor/common/loaders/mesh_loader.h"

#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

Scene::Scene(GLFWwindow* window)
	: job_system_(std::thread::hardware_concurrency() - 1, window),asset_manager_(job_system_){
}

void Scene::Start() {

	program_manager_.loadProgram("P_Forward", "../data/shaders/forward_vertex.vs", "../data/shaders/forward_fragment.fs");

	program_manager_.loadProgram("P_Shadow", "../data/shaders/shadow_vertex.vs", "../data/shaders/shadow_fragment.fs");
	program_manager_.loadProgram("P_Buffer", "../data/shaders/g_buffer_vertex.vs", "../data/shaders/g_buffer_fragment.fs");
	program_manager_.loadProgram("P_Light", "../data/shaders/deffered_light_vertex.vs", "../data/shaders/deffered_light_fragment.fs");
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

	view_port_.Create(1024, 1024, FramebufferTextureType::ViewPort);

	render_.Add(std::make_unique<DefferedRendering>(program_manager_.Get("P_Buffer"), program_manager_.Get("P_Light"), program_manager_.Get("P_SSR"), program_manager_.Get("P_Shadow")));
	render_.Add(std::make_unique<ForwardRendering>(program_manager_.Get("P_Forward"), program_manager_.Get("P_Shadow")));

	std::string main_directory = "../data/";

	asset_manager_.Register<Texture>(Texture::LoadTexture);
	asset_manager_.Register<Model>(MeshLoader::LoadModel);

	asset_manager_.LoadDirectory(main_directory);

	e_factory_.Register<Player>("Player");

	ecs_.AddEntity();
	ecs_.AddEntity();
	ecs_.AddEntity();

	Deserialize();

	for (auto& e : entities_) {
		e->Init();
	}
}


void Scene::Serialize()
{
	nlohmann::json json;

	json["entities"] = nlohmann::json::array();

	for (auto& e : entities_) {

		nlohmann::json entityJson;

		entityJson["type"] = e->GetName();
		entityJson["id"] = e->GetId();

		ecs_.SerializeComponents(entityJson, e->GetId());

		json["entities"].push_back(entityJson);
	}

	std::ofstream file("scene.json");

	if (file.is_open()) {
		file << json.dump(4);
	}
}


void Scene::Deserialize(){
		
	std::ifstream file("scene.json");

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
			size_t id = entityJson.at("id");

			
			CreateObjectWithId(type, id);

			DeserializeContext context{
				.assetManager = asset_manager_,
				.ecs = ecs_,
			};

			ecs_.DeserializeComponents(entityJson, id,context);
		}
}



void Scene::Update(float dt) {
	if (Input::IsKeyDown(Key::F4)) {
		Serialize();
	}

	if (Input::IsKeyDown(Key::W)) {
		camera.MoveForward(100.0f * dt);
	}

	if (Input::IsKeyDown(Key::S)) {
		camera.MoveForward(-100.0f * dt);
	}

	if (Input::IsKeyDown(Key::A)) {
		camera.MoveRight(-10.0f * dt);
	}

	if (Input::IsKeyDown(Key::D)) {
		camera.MoveRight(10.0f * dt);
	}

	if (Input::IsKeyDown(Key::Q)) {
		camera.MoveVertical(10.0f * dt);
	}

	if (Input::IsKeyDown(Key::E)) {
		camera.MoveVertical(-10.0f * dt);
	}

	auto mesh_cont = ecs_.GetContainer<MeshComponent>();

	for (auto mesh_it = mesh_cont.begin(); mesh_it != mesh_cont.end(); ++mesh_it) {
		if (!*mesh_it)continue;
		MeshComponent* m = *mesh_it;
		m->Update();
	}

	if (pause_)return;


	phy_system_.Update(ecs_.GetContainer<RigidBodyComponent>(), ecs_.GetContainer<ColliderComponent>(), ecs_.GetContainer<TransformComponent>(), dt);


	for (auto& e : entities_) {
		e->Update(dt);
	}

}


Framebuffer& Scene::Render() {

	glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
	glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);

	RenderContex context{
			.ecs = &ecs_,
			.cam = camera,
			.final_viewport = view_port_,
	};

	render_.Render(context);

	return view_port_;
}



