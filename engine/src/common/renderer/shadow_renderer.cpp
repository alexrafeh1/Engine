#include "Motor/common/renderer/shadow_renderer.h"
#include "Motor/common/components/light_component.h"
#include "Motor/common/components/transform_component.h"
#include "Motor/common/component_data/mesh_data.h"

ShadowRenderer::ShadowRenderer(std::shared_ptr<Program> shadow_program)
    : shadow_program_(std::move(shadow_program))
{
}

ShadowProjection ShadowRenderer::RenderShadowInfo(RenderContex& render, const LightComponent& light,
    TransformComponent& transform, int resolution, const std::vector<RenderItem>& casters)
{
    const ShadowProjection projection = light.type_ == LightType::Directional_Light
        ? ShadowMath::Directional(render.proj, render.view, light.direction, light.shadow_distance, resolution)
        : ShadowMath::Spot(glm::vec3(transform.GetWorldMatrix(*render.ecs)[3]), light.direction,
            light.outerCutoff, light.radius, resolution);

    // Reuse the opaque/masked render queue so depth and visible geometry agree,
    // including the transforms of glTF hierarchy nodes.
    shadow_program_->UseProgram();
    shadow_program_->SetUniform("uLightSpaceMatrix", projection.light_space);
    shadow_program_->SetUniform("uDiffuseTexture", 0);

    for (const auto& item : casters) {
        const auto& material = item.model->material[item.submesh->material_id];
        const bool masked = material.alphaMode == AlphaMode::Mask;
        const auto& textures = item.model->textures;
        const bool hasAlbedo = masked && material.albedo >= 0 &&
            static_cast<size_t>(material.albedo) < textures.size() && textures[material.albedo].has_value();
        if (hasAlbedo)
            textures[material.albedo]->Bind(0);

        shadow_program_->SetUniform("uModel", item.transform);
        shadow_program_->SetUniform("uAlphaMasked", masked);
        shadow_program_->SetUniform("uHasAlbedo", hasAlbedo);
        shadow_program_->SetUniform("uBaseAlpha", material.baseColorFactor.a);
        shadow_program_->SetUniform("uAlphaCutoff", material.alphaCutoff);
        glBindVertexArray(item.submesh->VAO_);
        glDrawElements(GL_TRIANGLES, item.submesh->index_count_, GL_UNSIGNED_INT, nullptr);
    }
    glBindVertexArray(0);
    return projection;
}
