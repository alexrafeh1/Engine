#ifndef __PARTICLE_COMPONENT_H__
#define __PARTICLE_COMPONENT_H__ 1

#include <vector>
#include "../deps/glm/glm.hpp"
#include <random>
#include "Motor/common/component_data/mesh_data.h"
#include <memory>
#include <future>
#include <nlohmann/json.hpp>


enum class MeshType {
	Quad = 0,
	Mesh
};


struct RenderParticles {
	std::vector<glm::vec3> posision = { glm::vec3(0.0f) };
	std::vector<glm::vec3> color = { glm::vec3(0.0f) };
	std::vector<float> size = { 0.0f };
};

struct Particles {
	std::vector<glm::vec3> posision = { glm::vec3(0.0f) };
	std::vector<float> velocity = { 0.0f };
	std::vector<float> time_alive = { 0.0f };
	std::vector<float> live_time = { 0.0f };
	std::vector<glm::vec3> dirrection = { glm::vec3(0.0f) };
	std::vector<glm::vec3> color = { glm::vec3(0.0f) };
	std::vector<float> size = { 0.0f };

	//Pool
	std::vector<size_t> free_index;
	std::vector<bool> is_alive = { false };
};

class ParticleComponent {

public:
	void Init();
	void Update(float dt);
	void Spawn();
	void Kill(size_t i);
	bool isAlive(size_t i);

	//Get
	size_t GetCount() {
		return count_;
	}


	RenderParticles& GetRenderInfo(){
		return render_info_;
	}

	void Serialize(nlohmann::json& json);
	void Deserialize(const nlohmann::json& json, struct DeserializeContext& context);

	//Parameters
	int amount_;

	float spawn_rate_;
	float live_time_;

	glm::vec3 dirrection_;

	//Color
	glm::vec3 color_start_;
	glm::vec3 color_end_;

	//Size
	float size_start_;
	float size_end_;

	//Velocity
	float velocity_start_;
	float velocity_end_;


	MeshType type_ = MeshType::Quad;

private:

	//time
	float size_time_;
	float color_time_;
	float timer_ = 0.0f;

	size_t count_ = 0;

	//Particles 
	Particles particles_;

	RenderParticles render_info_;

	std::mt19937 rng_{ std::random_device{}() };
	std::uniform_real_distribution<float> dist_{ -10.0f, 10.0f };
};

#endif // !__PARTICLE_COMPONENT_H__
