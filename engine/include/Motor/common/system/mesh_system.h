#ifndef __MESH_SYSTEM_H__
#define __MESH_SYSTEM_H__ 1

#include "Motor/common/manager/ecs_manager.h"
#include "Motor/common/components/mesh_component.h"

class MeshSystem {
public:
	void Update(ECSManager::Container<MeshComponent> mesh) {

		for (auto mesh_it = mesh.begin(); mesh_it != mesh.end(); ++mesh_it) {
			if (!*mesh_it)continue;
			MeshComponent* m = *mesh_it;
			m->Update();
		}
	}

};

#endif // !__MESH_SYSTEM_H__
