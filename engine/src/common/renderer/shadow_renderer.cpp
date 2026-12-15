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
    glm::mat4 matrix;

    glm::vec3 lightDir = glm::normalize(light->direction);
    glm::vec3 lightPos = -lightDir * 50.0f;

    glm::mat4 lightView = glm::lookAt(
        lightPos,
        glm::vec3(0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f)
    );

    glm::mat4 lightProjection;

    float near_plane = 0.1f;
    float far_plane = 100.0f;
    float fov = glm::radians(light->outerCutoff * 2.0f);
    float outerAngle = glm::radians(light->outerCutoff * 2.0f);

    switch (light->type_) {
    case LightType::Directional_Light:


        lightProjection = glm::ortho(
            -30.0f, 30.0f,
            -30.0f, 30.0f,
            near_plane, far_plane
        );

        matrix = lightProjection * lightView;
        break;

    case LightType::Point_Light:

        glm::mat4 world = transform->GetWorldMatrix(*render.ecs);

        glm::vec3 position = glm::vec3(world[3]);
        glm::vec3 direction = glm::normalize(light->direction);

        glm::vec3 up(0.0f, 1.0f, 0.0f);

        // Evitar que direction y up sean paralelos
        if (abs(glm::dot(direction, up)) > 0.99f)
            up = glm::vec3(0.0f, 0.0f, 1.0f);

        lightView = glm::lookAt(
            position,
            position + direction,
            up
        );

        lightProjection = glm::perspective(
            outerAngle * 2.0f,
            1.0f,
            near_plane,
            light->radius
        );

        matrix = lightProjection * lightView;
        break;

    case LightType::Spot_Light:

        break;


    }

    return matrix;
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


        shadow_program_->SetUniform("uModel", transform->GetWorldMatrix(*render.ecs));
        shadow_program_->SetUniform("uLightSpaceMatrix", lightSpaceMatrix);

        for (const auto& meshData : *mesh->GetMeshes()) {
            for (const auto& m : meshData.meshes) {
                glBindVertexArray(m.VAO_);
                glDrawElements(GL_TRIANGLES, m.index_count_, GL_UNSIGNED_INT, nullptr);
                glBindVertexArray(0);
            }
        }
    }

    return lightSpaceMatrix;
}

