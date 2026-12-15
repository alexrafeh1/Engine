#ifndef __MESH_COMPONENT_H__
#define __MESH_COMPONENT_H__ 1

#include <memory>
#include <future>
#include "Motor/common/dev/texture.h"
#include <nlohmann/json.hpp>
#include "Motor/common/component_data/mesh_data.h"

class MeshComponent {
public:
	MeshComponent();
	~MeshComponent();

	MeshComponent(const MeshComponent& other) = delete;
	MeshComponent& operator=(const MeshComponent& other) = delete;

	MeshComponent(MeshComponent&& other);
	MeshComponent& operator=(MeshComponent&& other);

	void SetModel(std::shared_future<std::shared_ptr<Model>> model) {
		model_ = model;
	}

	std::vector<Mesh>* GetMeshes() const{
		if (!IsValid())
			return nullptr;

		return &model_.get().get()->mesh;
	}

	bool IsReady() const
	{
		if (!model_.valid())
			return false;

		return model_.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
	}

	bool IsValid() const {
		if (!IsReady())return false;

		if (!model_.get().get())return false;

		return true;

	}


	const std::string& GetPath() {
		if (!IsValid()) return "Empty";

		return model_.get().get()->path;
	}

	const std::shared_future<std::shared_ptr<Model>> GetFutureModel() {
		return model_;
	}

	void Update()
	{
		if (!IsValid() && !dirty_)
			return;

		const auto* meshes = GetMeshes();

		if (!meshes)
			return;

		for (const auto& mesh : *meshes){
			for (const auto& submesh : mesh.meshes)
			{
				LoadToGpu::BindToVao(const_cast<GPUSubMesh&>(submesh));
			}
		}
		dirty_ = false;
	}

	Model* GetModel() {
		if (!IsValid())
			return nullptr;

		return model_.get().get();
	}

	void Serialize(nlohmann::json& json);
	void Deserialize(const nlohmann::json& json, struct DeserializeContext& context);



private:
	std::shared_future<std::shared_ptr<Model>> model_;
	bool dirty_ = true;
};

#endif