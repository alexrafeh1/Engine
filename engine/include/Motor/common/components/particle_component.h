#ifndef __PARTICLE_COMPONENT_H__
#define __PARTICLE_COMPONENT_H__ 1

#include <vector>
#include "../deps/glm/glm.hpp"
#include <random>
#include <nlohmann/json.hpp>


enum class MeshType {
	Quad = 0,
	Mesh
};


struct RenderParticles {
	std::vector<glm::vec3> posision;
	std::vector<glm::vec3> color;
	std::vector<float> size;
};

struct Particles {
	std::vector<glm::vec3> posision;
	std::vector<float> velocity;
	std::vector<float> time_alive;
	std::vector<float> live_time;
	std::vector<glm::vec3> dirrection;
	std::vector<glm::vec3> color;
	std::vector<float> size;

	//Pool
	std::vector<size_t> free_index;
	std::vector<bool> is_alive;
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
	int amount_{100};

	float spawn_rate_{0.1f};
	float live_time_{1.f};

	glm::vec3 dirrection_{0.f, 1.f, 0.f};

	//Color
	glm::vec3 color_start_{1.f};
	glm::vec3 color_end_{0.f};

	//Size
	float size_start_{1.f};
	float size_end_{0.f};

	//Velocity
	float velocity_start_{1.f};
	float velocity_end_{0.f};


	MeshType type_ = MeshType::Quad;

private:

	//time
	float timer_ = 0.0f;

	size_t count_ = 0;

	//Particles 
	Particles particles_;

	RenderParticles render_info_;

	std::mt19937 rng_{ std::random_device{}() };
	std::uniform_real_distribution<float> dist_{ -10.0f, 10.0f };
};

#endif // !__PARTICLE_COMPONENT_H__
