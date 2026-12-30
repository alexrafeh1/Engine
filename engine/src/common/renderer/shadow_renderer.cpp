#include "Motor/common/renderer/shadow_renderer.h"
#include "Motor/common/components/light_component.h"
#include "Motor/common/components/mesh_component.h"
#include "Motor/common/components/transform_component.h"
#include "Motor/common/component_data/mesh_data.h"

ShadowRenderer::ShadowRenderer(std::shared_ptr<Program> shadow_program):
    shadow_program_(std::move(shadow_program))
{

}


glm::mat4 ShadowRenderer::GetLightMatrix(RenderContex& render, LightComponent* light, TransformComponent* transform)
{
    const glm::vec3 direction = glm::length(light->direction) > 0.0001f
        ? glm::normalize(light->direction) : glm::vec3(0, 0, -1);
    const glm::vec3 up = glm::abs(direction.y) > 0.99f
        ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);
    if (light->type_ == LightType::Directional_Light) {
        const auto view = glm::lookAt(-direction * 50.f, glm::vec3(0), up);
        return glm::ortho(-30.f, 30.f, -30.f, 30.f, 0.1f, 100.f) * view;
    }
    const glm::vec3 position(transform->GetWorldMatrix(*render.ecs)[3]);
    const auto view = glm::lookAt(position, position + direction, up);
    const float fov = 2.f * glm::acos(glm::clamp(light->outerCutoff, 0.01f, 0.9999f));
    return glm::perspective(fov, 1.f, 0.1f, glm::max(0.11f, light->radius)) * view;
}


glm::mat4 ShadowRenderer::RenderShadowInfo(RenderContex& render, LightComponent* light, TransformComponent* transform) {
    auto mesh_container = render.ecs->GetContainer<MeshComponent>();
    auto transform_container = render.ecs->GetContainer<TransformComponent>();

    auto mesh_begin = mesh_container.begin();
    auto transform_begin = transform_container.begin();

    //Scene from light
    glm::mat4 lightSpaceMatrix = GetLightMatrix(render, light, transform);

    shadow_program_->UseProgram();
    for (mesh_begin, transform_begin; mesh_begin != mesh_container.end() && transform_begin != transform_container.end(); ++mesh_begin, ++transform_begin) {
        if (!*mesh_begin || !*transform_begin)continue;

        MeshComponent* mesh = *mesh_begin;
        TransformComponent* transform = *transform_begin;

        if (!mesh->IsValid())continue;


        shadow_program_->SetUniform("uLightSpaceMatrix", lightSpaceMatrix);
        const auto* model = mesh->GetModel();
        auto draw = [&](auto&& self, size_t index, const glm::mat4& parent) -> void {
            const auto& node = model->hierarchy[index];
            const auto world = parent * node.localMatrix;
            if (node.meshIndex >= 0 && size_t(node.meshIndex) < model->mesh.size()) {
                shadow_program_->SetUniform("uModel", world);
                for (const auto& m : model->mesh[node.meshIndex].meshes) {
                    glBindVertexArray(m.VAO_);
                    glDrawElements(GL_TRIANGLES, m.index_count_, GL_UNSIGNED_INT, nullptr);
                }
            }
            for (auto child : node.children) self(self, child, world);
        };
        for (auto root : model->roots)
            draw(draw, root, transform->GetWorldMatrix(*render.ecs));
    }

    return lightSpaceMatrix;
}

