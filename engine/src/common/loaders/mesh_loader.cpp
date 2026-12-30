#include "Motor/common/loaders/mesh_loader.h"
#include <filesystem>
#include <fastgltf/tools.hpp>
#include <iostream>


std::optional<Model> MeshLoader::LoadModel(std::string_view path)
{
    Model content;
    content.path = std::string(path);

    fastgltf::Parser parser(
        fastgltf::Extensions::KHR_materials_transmission |
        fastgltf::Extensions::KHR_materials_volume |
        fastgltf::Extensions::KHR_materials_ior |
        fastgltf::Extensions::KHR_materials_clearcoat |
        fastgltf::Extensions::KHR_materials_sheen |
        fastgltf::Extensions::KHR_materials_specular |
        fastgltf::Extensions::KHR_materials_emissive_strength |
        fastgltf::Extensions::KHR_materials_pbrSpecularGlossiness
    );

    std::filesystem::path filePath = std::filesystem::absolute(std::filesystem::path(path));
    std::filesystem::path directory = filePath.parent_path();
    directory = directory.lexically_normal();

    auto data = fastgltf::GltfDataBuffer::FromPath(filePath);

    if (data.error() != fastgltf::Error::None)
        return std::nullopt;

    auto asset = parser.loadGltf(
        data.get(),
        directory,
        fastgltf::Options::LoadExternalBuffers 
    );

    if (asset.error() != fastgltf::Error::None)
    {
        std::cerr << fastgltf::getErrorMessage(asset.error()) << '\n';
        return std::nullopt;
    }

    if (data.error() != fastgltf::Error::None)
        return std::nullopt;
    

    const auto& gltf = asset.get();


    content.textures.resize(gltf.images.size());

    for (size_t i = 0; i < gltf.images.size(); ++i)
    {
        const auto& sourceImage = gltf.images[i];

        if (const auto* imageData =
            std::get_if<fastgltf::sources::URI>(&sourceImage.data))
        {
            std::filesystem::path imagePath =
                imageData->uri->fspath();

            if (imagePath.is_relative())
                imagePath = directory / imagePath;

            imagePath = std::filesystem::absolute(imagePath).lexically_normal();

            content.textures[i] = Texture::LoadTexture(imagePath.string());
        } else if (auto* view = std::get_if<fastgltf::sources::BufferView>(&sourceImage.data)) {
            const auto bytes = fastgltf::DefaultBufferDataAdapter{}(gltf, view->bufferViewIndex);
            content.textures[i] = Texture::UploadToGpu(
                reinterpret_cast<const unsigned char*>(bytes.data()), bytes.size());
        } else if (auto* image = std::get_if<fastgltf::sources::Array>(&sourceImage.data)) {
            content.textures[i] = Texture::UploadToGpu(
                reinterpret_cast<const unsigned char*>(image->bytes.data()), image->bytes.size());

        }
    }

    content.material.resize(gltf.materials.size() + 1); // glTF default material

    for (size_t i = 0; i < gltf.materials.size(); ++i)
    {
        const auto& sourceMaterial = gltf.materials[i];
        auto& material = content.material[i];

        const auto& pbr = sourceMaterial.pbrData;

        material.baseColorFactor = glm::vec4(
            pbr.baseColorFactor[0],
            pbr.baseColorFactor[1],
            pbr.baseColorFactor[2],
            pbr.baseColorFactor[3]
        );

        material.metallicFactor = pbr.metallicFactor;
        material.roughnessFactor = pbr.roughnessFactor;

        switch (sourceMaterial.alphaMode) {
        case fastgltf::AlphaMode::Opaque:
            material.alphaMode = AlphaMode::Opaque;
            break;
        case fastgltf::AlphaMode::Mask:
            material.alphaMode = AlphaMode::Mask;
            break;
        case fastgltf::AlphaMode::Blend:
            material.alphaMode = AlphaMode::Blend;
            break;
        }
        material.alphaCutoff = sourceMaterial.alphaCutoff;

        // Albedo
        if (pbr.baseColorTexture.has_value())
        {
            size_t textureIndex = pbr.baseColorTexture->textureIndex;

            const auto& texture = gltf.textures[textureIndex];

            if (texture.imageIndex.has_value())
                material.albedo = static_cast<int32_t>(*texture.imageIndex);
        }

        // Normal
        if (sourceMaterial.normalTexture.has_value())
        {
            size_t textureIndex =
                sourceMaterial.normalTexture->textureIndex;

            const auto& texture = gltf.textures[textureIndex];

            if (texture.imageIndex.has_value())
                material.normal = static_cast<int32_t>(*texture.imageIndex);
        }

        // Metallic / Roughness
        if (pbr.metallicRoughnessTexture.has_value())
        {
            size_t textureIndex =
                pbr.metallicRoughnessTexture->textureIndex;

            const auto& texture = gltf.textures[textureIndex];

            if (texture.imageIndex.has_value())
                material.metallicRoughness = static_cast<int32_t>(*texture.imageIndex);
        }

        // Occlusion
        if (sourceMaterial.occlusionTexture.has_value())
        {
            size_t textureIndex =
                sourceMaterial.occlusionTexture->textureIndex;

            const auto& texture = gltf.textures[textureIndex];

            if (texture.imageIndex.has_value()) material.ao = static_cast<int32_t>(*texture.imageIndex);
        }

        // Emissive
        if (sourceMaterial.emissiveTexture.has_value())
        {
            size_t textureIndex = sourceMaterial.emissiveTexture->textureIndex;

            const auto& texture = gltf.textures[textureIndex];

            if (texture.imageIndex.has_value())
                material.emissive = static_cast<int32_t>(*texture.imageIndex);
        }
    }



    content.mesh.resize(gltf.meshes.size());

    for (size_t i = 0; i < gltf.meshes.size(); ++i)
    {
        const auto& sourceMesh = gltf.meshes[i];
        Mesh& mesh = content.mesh[i];

        for (const auto& sourcePrimitive : sourceMesh.primitives)
        {
            auto cpuSubmesh = LoadSubMesh(gltf, sourcePrimitive);

            if (!cpuSubmesh)
                continue;

            auto gpuSubmesh = LoadToGpu::CreateMesh(cpuSubmesh);

            if (gpuSubmesh)
                mesh.meshes.push_back(std::move(*gpuSubmesh));
        }
    }


    content.hierarchy.resize(gltf.nodes.size());

    for (size_t i = 0; i < gltf.nodes.size(); ++i)
    {
        const auto& sourceNode = gltf.nodes[i];

        Hierarchy& hierarchy = content.hierarchy[i];

        hierarchy.id = i;

        const auto matrix = fastgltf::getTransformMatrix(sourceNode);

        for (size_t column = 0; column < 4; ++column)
        {
            for (size_t row = 0; row < 4; ++row)
            {
                hierarchy.localMatrix[column][row] =
                    static_cast<float>(matrix[column][row]);
            }
        }

        if (sourceNode.meshIndex.has_value())
        {
            const size_t meshIndex = *sourceNode.meshIndex;

            if (meshIndex < content.mesh.size())
            {
                hierarchy.meshIndex =
                    static_cast<int32_t>(meshIndex);
            }
        }

   

        for (size_t child : sourceNode.children)
        {
            hierarchy.children.push_back(child);

            if (child < content.hierarchy.size())
            {
                content.hierarchy[child].parentIndex =
                    static_cast<int32_t>(i);
            }
        }
    }

    for (size_t i = 0; i < content.hierarchy.size(); ++i)
    {
        if (content.hierarchy[i].parentIndex == -1)
            content.roots.push_back(i);
    }


    return content;

}

std::optional<CPUSubMesh> MeshLoader::LoadSubMesh(const fastgltf::Asset& asset, const fastgltf::Primitive& source)
{

    CPUSubMesh submesh;

    auto position = source.findAttribute("POSITION");

    if (position == source.attributes.end())
    {
       return std::nullopt;
    }

    const auto& positionAccessor = asset.accessors[position->accessorIndex];

    const size_t vertexCount = positionAccessor.count;

    submesh.mesh.veretex.resize(vertexCount);

    // POSITION
    fastgltf::iterateAccessorWithIndex<glm::vec3>(
        asset,
        positionAccessor,
        [&](glm::vec3 value, size_t index)
        {
            submesh.mesh.veretex[index].position = value;
        }
    );

    // NORMAL
    auto normal = source.findAttribute("NORMAL");

    if (normal != source.attributes.end())
    {
        const auto& accessor =
            asset.accessors[normal->accessorIndex];

        fastgltf::iterateAccessorWithIndex<glm::vec3>(asset,accessor,
            [&](glm::vec3 value, size_t index)
            {
                submesh.mesh.veretex[index].normal = value;
            }
        );
    }

    // UV
    auto uv = source.findAttribute("TEXCOORD_0");

    if (uv != source.attributes.end())
    {
        const auto& accessor = asset.accessors[uv->accessorIndex];

        fastgltf::iterateAccessorWithIndex<glm::vec2>(asset,accessor,
            [&](glm::vec2 value, size_t index)
            {
                submesh.mesh.veretex[index].uv = value;
            }
        );
    }

    // TANGENT
    auto tangent = source.findAttribute("TANGENT");

    if (tangent != source.attributes.end())
    {
        const auto& accessor = asset.accessors[tangent->accessorIndex];

        fastgltf::iterateAccessorWithIndex<glm::vec4>( asset,accessor,
            [&](glm::vec4 value, size_t index)
            {
                submesh.mesh.veretex[index].tangent = value;
            }
        );
    }

    // INDEX
    if (source.indicesAccessor.has_value())
    {
        const auto& accessor =  asset.accessors[*source.indicesAccessor];

        submesh.mesh.index.resize(accessor.count);

        fastgltf::iterateAccessorWithIndex<uint32_t>( asset,accessor,
            [&](uint32_t value, size_t index)
            {
                submesh.mesh.index[index] = value;
            }
        );
    }else{
        submesh.mesh.index.resize(vertexCount);

        for (uint32_t i = 0; i < vertexCount; ++i)
            submesh.mesh.index[i] = i;
    }

    if (source.materialIndex.has_value()){
        submesh.material_id = static_cast<uint32_t>(*source.materialIndex);
    }
    else {
        submesh.material_id = static_cast<int32_t>(asset.materials.size());
    }

    return submesh;
}
