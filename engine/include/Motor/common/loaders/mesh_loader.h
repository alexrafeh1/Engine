#ifndef __MESH_LOADER_H__ 
#define __MESH_LOADER_H__ 1


#include "Motor/common/component_data/mesh_data.h"
#include "memory"
#include <string>
#include "Motor/common/dev/texture.h"


#include <fastgltf/core.hpp>
#include <fastgltf/tools.hpp>
#include <fastgltf/glm_element_traits.hpp>


class MeshLoader {
public:
	MeshLoader() = default;
	~MeshLoader() = default;

	static std::optional<Model> LoadModel(std::string_view path);
	static std::optional<CPUSubMesh> LoadSubMesh(const fastgltf::Asset& asset,const fastgltf::Primitive& source);



	//static std::optional<ModelSource> LoadMesh(std::string path, AssetManager& asset_manager);

	//static std::optional<ModelAsset> LoadModel(std::string_view path,AssetManager& asset_manager);
	
private:
	//static void ProcessNode(struct aiNode* node, const struct aiScene* scene, std::vector<MeshSource>& meshes, const std::string& path, AssetManager& asset_manager);
	//static MeshSource ProcessMesh(struct aiMesh* mesh, const aiScene* scene, const std::string& path, AssetManager& asset_manager);
};

#endif // !__MESH_LOADER_H__ 
