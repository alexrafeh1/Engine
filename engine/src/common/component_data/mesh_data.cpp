#include "Motor/common/component_data/mesh_data.h"
#include <utility>

GPUSubMesh::~GPUSubMesh() {
    if (VAO_) glDeleteVertexArrays(1, &VAO_);
}

GPUSubMesh::GPUSubMesh(GPUSubMesh&& other) noexcept {
    *this = std::move(other);
}

GPUSubMesh& GPUSubMesh::operator=(GPUSubMesh&& other) noexcept {
    if (this != &other) {
        if (VAO_) glDeleteVertexArrays(1, &VAO_);
        VAO_ = std::exchange(other.VAO_, 0);
        buffer_ = std::move(other.buffer_);
        material_id = other.material_id;
        index_count_ = other.index_count_;
    }
    return *this;
}


std::optional<GPUSubMesh> LoadToGpu::CreateMesh(std::optional<CPUSubMesh>& source)
{
    if (!source.has_value())return std::nullopt;

    CPUSubMesh& cpu_mesh = *source;

    if (cpu_mesh.mesh.veretex.empty())
        return std::nullopt;

    GPUSubMesh meshData;

    meshData.buffer_ = std::make_unique<Buffer>();
    meshData.buffer_->UploadBuffer(cpu_mesh.mesh.veretex.data(), cpu_mesh.mesh.veretex.size() * sizeof(Vertex), GL_ARRAY_BUFFER);
    meshData.buffer_->UploadBuffer(cpu_mesh.mesh.index.data(), cpu_mesh.mesh.index.size() * sizeof(uint32_t), GL_ELEMENT_ARRAY_BUFFER);

    meshData.material_id = cpu_mesh.material_id;

    meshData.index_count_ = static_cast<GLsizei>(cpu_mesh.mesh.index.size());

    return meshData;
}

void LoadToGpu::BindToVao(GPUSubMesh& mesh)
{
    if (mesh.VAO_) return;
    glCreateVertexArrays(1, &mesh.VAO_);

    mesh.buffer_->BindVertexBuffer(sizeof(Vertex), mesh.VAO_);

    mesh.buffer_->BindIndexBuffer(mesh.VAO_);

    mesh.buffer_->VertexAttributePointer(0, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, position), mesh.VAO_);
    mesh.buffer_->VertexAttributePointer(1, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, normal), mesh.VAO_);
    mesh.buffer_->VertexAttributePointer(2, 2, GL_FLOAT, GL_FALSE, offsetof(Vertex, uv), mesh.VAO_);
    mesh.buffer_->VertexAttributePointer(3, 4, GL_FLOAT, GL_FALSE, offsetof(Vertex, tangent), mesh.VAO_);
}
