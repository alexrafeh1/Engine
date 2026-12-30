#ifndef __MESH_DATA_H__
#define __MESH_DATA_H__

#include "Motor/common/dev/buffer.h"
#include <memory>
#include <optional>
#include "../deps/glm/glm.hpp"
#include <vector>
#include "Motor/common/dev/texture.h"
#include <future>




struct Vertex {
	glm::vec3 position;
	glm::vec3 normal;
	glm::vec2 uv;
	glm::vec4 tangent;
};


struct StaticMesh{
	std::vector<Vertex> veretex;
	std::vector<uint32_t> index;
};

struct MaterialTextures
{
	std::shared_future<std::shared_ptr<Texture>> albedo;
	std::shared_future<std::shared_ptr<Texture>> normal;
	std::shared_future<std::shared_ptr<Texture>> roughness;
	std::shared_future<std::shared_ptr<Texture>> metallic;
	std::shared_future<std::shared_ptr<Texture>> ao;
};

enum class AlphaMode {
	Opaque,
	Mask,
	Blend
};

struct Material
{
	AlphaMode alphaMode = AlphaMode::Opaque;
	float alphaCutoff = 0.5f;
	int32_t albedo = -1;
	int32_t normal = -1;
	int32_t metallicRoughness = -1;
	int32_t ao = -1;
	int32_t emissive = -1;

	glm::vec4 baseColorFactor{ 1.0f };
	float metallicFactor = 1.0f;
	float roughnessFactor = 1.0f;
};


struct CPUSubMesh {
	StaticMesh mesh;
	int32_t material_id = -1;
};

struct GPUSubMesh {
	unsigned int VAO_ = 0;
	std::unique_ptr<Buffer> buffer_;
	int32_t material_id = -1;
	GLsizei index_count_ = 0;

	GPUSubMesh() = default;

	GPUSubMesh(const GPUSubMesh&) = delete;
	GPUSubMesh& operator=(const GPUSubMesh&) = delete;

	~GPUSubMesh();
	GPUSubMesh(GPUSubMesh&&) noexcept;
	GPUSubMesh& operator=(GPUSubMesh&&) noexcept;
};

struct Hierarchy {
	size_t id;
	int32_t meshIndex = -1;
	int32_t parentIndex = -1;
	glm::mat4 localMatrix{ 1.0f };
	std::vector<size_t> children;
};


struct Mesh {
	std::vector<GPUSubMesh> meshes;
	std::string name;

	Mesh() = default;

	Mesh(const Mesh&) = delete;
	Mesh& operator=(const Mesh&) = delete;

	Mesh(Mesh&&) noexcept = default;
	Mesh& operator=(Mesh&&) noexcept = default;
};

struct Model {
	std::vector<Mesh> mesh;
	std::vector<Material> material;
	std::vector<std::optional<Texture>> textures;
	std::vector<Hierarchy> hierarchy;
	std::vector<size_t> roots;
	std::string path;

	Model() = default;

	Model(const Model&) = delete;
	Model& operator=(const Model&) = delete;

	Model(Model&&)  noexcept = default;
	Model& operator=(Model&&) noexcept = default;
};

class LoadToGpu {
public:
	static std::optional<GPUSubMesh> CreateMesh(std::optional<CPUSubMesh>& source);
	static void BindToVao(GPUSubMesh& mesh);

};


#endif // !__MESH_DATA_H__
