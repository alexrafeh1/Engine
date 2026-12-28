#ifndef __PARTICLE_SYSTEM_H__
#define __PARTICLE_SYSTEM_H__ 1

#include "Motor/common/manager/ecs_manager.h"
#include "Motor/common/components/particle_component.h"


class ParticleSystem {
public:

	void Init(ECSManager::Container<ParticleComponent> particles) {
		for (auto particle_begin = particles.begin(); particle_begin != particles.end(); ++particle_begin) {
			if (!*particle_begin)continue;
			ParticleComponent* particle = *particle_begin;
			particle->Init();
		}
	}

	void Update(ECSManager::Container<ParticleComponent> particles,float dt) {

		for (auto particle_begin = particles.begin(); particle_begin != particles.end(); ++particle_begin) {
			if (!*particle_begin)continue;
			ParticleComponent* particle = *particle_begin;
			particle->Update(dt);
		}
	}
};

#endif // !__PARTICLE_SYSTEM_H__
