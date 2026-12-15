#include "Motor/common/renderer/forward_renderer.h"
#include "Motor/common/components/material_component.h"
#include "Motor/common/components/light_component.h"
#include "Motor/common/components/mesh_component.h"
#include "Motor/common/components/transform_component.h"
#include "Motor/common/component_data/mesh_data.h"
#include "Motor/common/components/camera_component.h"
#include <algorithm>

ForwardRendering::ForwardRendering(std::shared_ptr<Program> program, std::shared_ptr<Program> shadow):
    lights_program_(program)
{

    shadow_buffer_ = std::make_unique<Framebuffer>();
    shadow_buffer_->Create(8192, 8192, FramebufferTextureType::Shadows);

    shadow_render_ = std::make_unique<ShadowRenderer>(shadow);
}

void ForwardRendering::Render(RenderContex& render)
{
    render.final_viewport.Bind();
    RenderGeometry(render);
    render.final_viewport.Unbind();
}


inline float DistanceToCamera(const glm::vec3& pos, const glm::vec3& camPos)
{
    return glm::length(camPos - pos);
}


std::vector<RenderFromDistance> ForwardRendering::GetGeometry(RenderContex& render)
{
    std::vector<RenderFromDistance> geometry_v;

    auto transforms = render.ecs->GetContainer<TransformComponent>();
    auto materials = render.ecs->GetContainer<MaterialComponent>();
    auto meshes = render.ecs->GetContainer<MeshComponent>();

    auto transformIt = transforms.begin();
    auto materialIt = materials.begin();
    auto meshIt = meshes.begin();

    for (transformIt, materialIt, meshIt; transformIt != transforms.end() && materialIt != materials.end() && meshIt != meshes.end(); ++transformIt, ++materialIt, ++meshIt) {
        if (!*transformIt || !*materialIt || !*meshIt)
            continue;

        TransformComponent* transform = *transformIt;
        MaterialComponent* material = *materialIt;
        MeshComponent* mesh = *meshIt;

        if (!mesh->IsValid())continue;

        glm::mat4 world = transform->GetWorldMatrix(*render.ecs);
        glm::vec3 position = glm::vec3(world[3]);

        RenderFromDistance geometry;

        geometry.material = material;
        geometry.mesh = mesh;
        geometry.transform = transform;
        geometry.distance = DistanceToCamera(position, render.cam.position);

        geometry_v.push_back(geometry);
    }

    return geometry_v;
}


void ForwardRendering::RenderNode(Model* model, size_t nodeIndex, const glm::mat4& parentMatrix)
{
    const Hierarchy& node = model->hierarchy[nodeIndex];

    glm::mat4 globalMatrix = parentMatrix * node.localMatrix;

    if (node.meshIndex >= 0)
    {
        const Mesh& mesh = model->mesh[node.meshIndex];

        glm::mat4 finalMatrix = globalMatrix;

        lights_program_->SetUniform("uModel", finalMatrix);

        for (const auto& m : mesh.meshes)
        {

            bool albedo = false;
            bool normal = false;
            bool roughness = false;
            bool metallic = false;
            bool emisive = false;
            bool ao = false;

            if (m.material_id >= 0 && static_cast<size_t>(m.material_id) < model->material.size()) {
                Material* mat = &model->material[m.material_id];

                if (mat->baseColorFactor.w == 1.0f)continue;

                lights_program_->SetUniform("uColor", mat->baseColorFactor);

                if (mat->albedo >= 0 && model->images[mat->albedo]) {
                    model->images[mat->albedo]->Bind(0);
                    albedo = true;
                }

                if (mat->normal >= 0 && model->images[mat->normal]) {
                    model->images[mat->normal]->Bind(1);
                    normal = true;
                }

                if (mat->metallicRoughness >= 0 && model->images[mat->metallicRoughness]) {
                    model->images[mat->metallicRoughness]->Bind(2);
                    roughness = true;
                    metallic = true;
                }

                if (mat->emissive >= 0 && model->images[mat->emissive]) {
                    model->images[mat->emissive]->Bind(3);
                    emisive = true;
                }


                if (mat->ao >= 0 && model->images[mat->ao]) {
                    model->images[mat->ao]->Bind(4);
                    ao = true;
                }

            }


            lights_program_->SetUniform("uHasAlbedo", albedo);
            lights_program_->SetUniform("uHasNormal", normal);
            lights_program_->SetUniform("uHasRoughness", roughness);
            lights_program_->SetUniform("uHasMetallic", metallic);
            lights_program_->SetUniform("uHasEmissive", emisive);
            lights_program_->SetUniform("uHasAO", ao);

            lights_program_->SetUniform("uDiffuseTexture", 0);
            lights_program_->SetUniform("uNormalTexture", 1);
            lights_program_->SetUniform("uRoughnessTexture", 2);
            lights_program_->SetUniform("uMetallicTexture", 2);
            lights_program_->SetUniform("uEmissiveTexture", 3);
            lights_program_->SetUniform("uAOTexture", 4);

            glEnable(GL_CULL_FACE);
            glCullFace(GL_BACK);
             glFrontFace(GL_CCW);
            glBindVertexArray(m.VAO_);
            glDrawElements(GL_TRIANGLES, m.index_count_, GL_UNSIGNED_INT, nullptr);
            glBindVertexArray(0);
        }
    }

    for (size_t child : node.children)
    {
        RenderNode(model, child, globalMatrix);
    }
}

void ForwardRendering::RenderGeometry(RenderContex& render)
{

    std::vector<RenderFromDistance> geomety_v = GetGeometry(render);

    if (geomety_v.empty())return;

    std::sort(geomety_v.begin(), geomety_v.end(), [](const RenderFromDistance& a, const RenderFromDistance& b) {
        return a.distance > b.distance;
    });

    int height = render.final_viewport.GetHeight();
    int width = render.final_viewport.GetWidth();

    auto lights = render.ecs->GetContainer<LightComponent>();
    auto lights_transform = render.ecs->GetContainer<TransformComponent>();

    auto lightIt = lights.begin();
    auto light_transformIt = lights_transform.begin();

    //Multipass
    bool first_light = true;
    for (lightIt, light_transformIt; lightIt != lights.end() && light_transformIt != lights_transform.end(); ++lightIt, ++light_transformIt) {

        if (!*lightIt)continue;
        if (!*light_transformIt)continue;

        LightComponent* light = *lightIt;
        TransformComponent* light_transform = *light_transformIt;

        lights_program_->UseProgram();

        glViewport(0, 0, width, height);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);

        lights_program_->SetUniform("uFirstLight", first_light);


    for (auto& g : geomety_v) {

        TransformComponent* transform = g.transform;
        MaterialComponent* material = g.material;
        MeshComponent* mesh = g.mesh;

        if (!mesh->IsValid())continue;


            float aspect = static_cast<float>(width) / static_cast<float>(height);
            lights_program_->SetUniform("uModel", transform->GetWorldMatrix(*render.ecs));
            lights_program_->SetUniform("uView", render.cam.GetViewMatrix());

            lights_program_->SetUniform("uProjection", render.cam.GetProjectionMatrix(aspect));
            lights_program_->SetUniform("uRoughness", material->GetRoughness());
            lights_program_->SetUniform("uMetallic", material->GetMetallic());
            lights_program_->SetUniform("uAO", material->GetAO());

            //Light info
            SetLightUniforms(light);
            glm::mat4 world = light_transform->GetWorldMatrix(*render.ecs);
            glm::vec3 position = glm::vec3(world[3]);

            lights_program_->SetUniform("light_pos", position);
            Model* model = mesh->GetModel();

            glm::mat4 entityMatrix = transform->GetWorldMatrix(*render.ecs);

            for (size_t root : model->roots)
            {
                RenderNode(model, root, entityMatrix);
            }


        }
        first_light = false;
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}



void ForwardRendering::SetLightUniforms(LightComponent* light) {
    lights_program_->SetUniform("light_dirr", light->direction);
    lights_program_->SetUniform("light_color", light->color);
    lights_program_->SetUniform("light_intensity", light->intensity);
    lights_program_->SetUniform("light_radius", light->radius);
    lights_program_->SetUniform("light_outerCutoff", light->outerCutoff);
    lights_program_->SetUniform("light_inerCutoff", light->inerCutoff);
    lights_program_->SetUniform("light_type", static_cast<int>(light->type_));
}

