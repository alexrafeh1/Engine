#include "Motor/common/components/particle_component.h"

void ParticleComponent::Init(){

	count_ = 0;

	//clear 
	particles_.free_index.clear();
	particles_.is_alive.clear();

	particles_.color.clear();
	particles_.posision.clear();
	particles_.size.clear();

	particles_.dirrection.clear();
	particles_.live_time.clear();
	particles_.time_alive.clear();
	particles_.velocity.clear();

	//resize
	particles_.free_index.resize(amount_);
	particles_.is_alive.resize(amount_, false);

	particles_.free_index.resize(amount_);
	particles_.is_alive.resize(amount_, false);
	particles_.posision.resize(amount_);
	particles_.color.resize(amount_);
	particles_.size.resize(amount_);
	particles_.velocity.resize(amount_);
	particles_.live_time.resize(amount_);
	particles_.time_alive.resize(amount_,0.0f);


	for (int i = 0; i < amount_; i++) {
		particles_.free_index[i] = i;
	}
}




void ParticleComponent::Update(float dt) {
	render_info_.color.clear();
	render_info_.posision.clear();
	render_info_.size.clear();
	
	timer_ += dt;
	color_time_ += dt;
	size_time_ += dt;

	if (timer_ >= spawn_rate_) {
		Spawn();
		timer_ = 0.0f;
	}

	for (int i = 0; i < amount_; i++) {
		if (!isAlive(i))continue;

		particles_.time_alive[i] += dt;

		if (particles_.time_alive[i] >= live_time_) {
			Kill(i);
			continue;
		}

		//Update 
		float t = particles_.time_alive[i] / live_time_;

		//Velocity
		particles_.velocity[i] = glm::mix(velocity_start_, velocity_end_, glm::clamp(t, 0.0f, 1.0f));
		
		//Color
		particles_.color[i] = glm::mix(color_start_, color_end_, glm::clamp(t, 0.0f, 1.0f));
		//Size
		particles_.size[i] = glm::mix(size_start_, size_end_, glm::clamp(t, 0.0f, 1.0f));

		//Position
		particles_.posision[i] += particles_.velocity[i] * dirrection_ * dt;



		render_info_.posision.push_back(particles_.posision[i]);
		render_info_.color.push_back(particles_.color[i]);
		render_info_.size.push_back(particles_.size[i]);
	}
}

void ParticleComponent::Spawn()
{
	if (particles_.free_index.empty())
		return;

	count_++;

	size_t index = particles_.free_index.back();
	particles_.free_index.pop_back();

	particles_.is_alive[index] = true;

	particles_.time_alive[index] = 0.0f;
	particles_.posision[index] = { dist_(rng_),dist_(rng_) ,dist_(rng_) };
	particles_.velocity[index] = velocity_start_;

	particles_.color[index] = color_start_;
	particles_.size[index] = size_start_;
	particles_.velocity[index] = velocity_start_;

}

void ParticleComponent::Kill(size_t index)
{
	count_--;

	particles_.free_index.push_back(index);
	particles_.is_alive[index] = false;
}

bool ParticleComponent::isAlive(size_t i)
{
		if (i > amount_)
			return false;

		if (particles_.is_alive[i] == true) {
			return true;
		}

		return false;
}




void ParticleComponent::Serialize(nlohmann::json& json) {

	json["ParticleComponent"]["amount"] = amount_;
	json["ParticleComponent"]["spawn"] = spawn_rate_;

	json["ParticleComponent"]["live"] = live_time_;

	json["ParticleComponent"]["dirrection"] = { 
		dirrection_.x,
		dirrection_.y,
		dirrection_.z };

	json["ParticleComponent"]["color_start"] = {
		color_start_.x,
		color_start_.y,
		color_start_.z };

	json["ParticleComponent"]["color_end"] = {
		color_end_.x,
		color_end_.y,
		color_end_.z };


	json["ParticleComponent"]["size_start"] = size_start_;
	json["ParticleComponent"]["size_end"] = size_end_;

	json["ParticleComponent"]["velocity_start"] = velocity_start_;
	json["ParticleComponent"]["velocity_end"] = velocity_end_;

}

void ParticleComponent::Deserialize(const nlohmann::json& json, DeserializeContext& context)
{
	const auto& data = json["ParticleComponent"];

	amount_ = data["amount"];
	spawn_rate_ = json["ParticleComponent"]["spawn"];
    live_time_ = json["ParticleComponent"]["live"];

	const auto& dirrection = data["dirrection"];
	const auto& color_start = data["color_start"];
	const auto& color_end = data["color_end"];

	dirrection_.x = dirrection[0];
	dirrection_.y = dirrection[1];
	dirrection_.z = dirrection[2];

	color_start_.x = color_start[0];
	color_start_.y = color_start[1];
	color_start_.z = color_start[2];

	color_end_.x = color_end[0];
	color_end_.y = color_end[1];
	color_end_.z = color_end[2];

	size_start_ = json["ParticleComponent"]["size_start"];
	size_end_ = json["ParticleComponent"]["size_end"];

	velocity_start_ = json["ParticleComponent"]["velocity_start"];
	velocity_end_ = json["ParticleComponent"]["velocity_end"];
}