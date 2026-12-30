#include "Motor/common/renderer/forward_deferred_renderer.h"
#include "Motor/common/components/material_component.h"
#include "Motor/common/components/light_component.h"
#include "Motor/common/components/mesh_component.h"
#include "Motor/common/components/transform_component.h"
#include "Motor/common/component_data/mesh_data.h"
#include "Motor/common/components/camera_component.h"


float vertices[] = {
    -1.0f, -1.0f, 0.0f, 0.0f,
     1.0f, -1.0f, 1.0f, 0.0f,
     1.0f,  1.0f, 1.0f, 1.0f,
    -1.0f,  1.0f, 0.0f, 1.0f
};
unsigned int indices[] = {
    0, 1, 2,
    2, 3, 0
};

ForwardDeferredRendering::ForwardDeferredRendering(
    std::shared_ptr<Program> buffer_program,
    std::shared_ptr<Program> light_program,
    std::shared_ptr<Program> forward_program,
    std::shared_ptr<Program> shadow_program)
    : G_Buffer_Program_(std::move(buffer_program)),
    Light_Program_(std::move(light_program)),
    Forward_Program_(std::move(forward_program))
{
    G_Buffer_ = std::make_unique<Framebuffer>();
    G_Buffer_->Create(1024, 1024, FramebufferTextureType::GBuffer);
    Light_Buffer_ = std::make_unique<Framebuffer>();
    Light_Buffer_->Create(1024, 1024, FramebufferTextureType::Lights);
    Shadow_Buffer_ = std::make_unique<Framebuffer>();
    Shadow_Buffer_->Create(2048, 2048, FramebufferTextureType::Shadows);
    shadow_render_ = std::make_unique<ShadowRenderer>(shadow_program);

    glCreateVertexArrays(1, &VAO);
    glCreateBuffers(1, &VBO);
    glCreateBuffers(1, &EBO);
    glNamedBufferData(VBO, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glNamedBufferData(EBO, sizeof(indices), indices, GL_STATIC_DRAW);
    glVertexArrayVertexBuffer(VAO, 0, VBO, 0, 4 * sizeof(float));
    glVertexArrayElementBuffer(VAO, EBO);

    glEnableVertexArrayAttrib(VAO, 0);
    glVertexArrayAttribFormat(VAO, 0, 2, GL_FLOAT, GL_FALSE, 0);
    glVertexArrayAttribBinding(VAO, 0, 0);
    glEnableVertexArrayAttrib(VAO, 1);
    glVertexArrayAttribFormat(VAO, 1, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float));
    glVertexArrayAttribBinding(VAO, 1, 0);
}




void ForwardDeferredRendering::RenderOpaque(RenderContex& render){
    
    int height = render.final_viewport.GetHeight();
    int width = render.final_viewport.GetWidth();

    G_Buffer_->Bind();
    glViewport(0, 0, width, height);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glDisable(GL_BLEND);

    RenderGBuffer(render);
    G_Buffer_->Unbind();
    RenderLights(render);
}


void ForwardDeferredRendering::RenderTransparent(RenderContex& render)
{
    int height = render.final_viewport.GetHeight();
    int width = render.final_viewport.GetWidth();
    if (height == 0 || width == 0)
        return;

    Forward_Program_->UseProgram();

    glViewport(0, 0, width, height);

    auto lights = render.ecs->GetContainer<LightComponent>();
    auto transforms = render.ecs->GetContainer<TransformComponent>();
    auto lightIt = lights.begin();
    auto transformIt = transforms.begin();

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);



    Forward_Program_->SetUniform("uView", render.view);
    Forward_Program_->SetUniform("uCamPos", render.cam_pos);
    Forward_Program_->SetUniform("uProjection", render.proj);
    Forward_Program_->SetUniform("uRoughness", 0.3f);
    Forward_Program_->SetUniform("uMetallic", 0.5f);
    Forward_Program_->SetUniform("uAO", 1.0f);


    bool firstLight = true;
    for (; lightIt != lights.end() && transformIt != transforms.end(); ++lightIt, ++transformIt)
    {
        if (!*lightIt || !*transformIt)
            continue;

        LightComponent* light = *lightIt;
        TransformComponent* lightTransform = *transformIt;

        Forward_Program_->SetUniform("uFirstLight", firstLight);

        SetLightUniforms(Forward_Program_.get(), light);

        glm::mat4 world = lightTransform->GetWorldMatrix(*render.ecs);
        Forward_Program_->SetUniform("light_pos", glm::vec3(world[3]));

        for (auto& transparent : render_queue_.transparent)
        {
            Forward_Program_->SetUniform("uModel", transparent.transform);
            Material* mat = &transparent.model->material[transparent.submesh->material_id];
            Forward_Program_->SetUniform("uColor", mat->baseColorFactor);
            Forward_Program_->SetUniform("uMetallic", mat->metallicFactor);
            Forward_Program_->SetUniform("uRoughness", mat->roughnessFactor);

            bool albedo = false;
            bool normal = false;
            bool roughness = false;
            bool emissive = false;
            bool ao = false;

            auto& textures = transparent.model->textures;

            if (mat->albedo >= 0 && static_cast<size_t>(mat->albedo) < textures.size() && textures[mat->albedo])
            {
                textures[mat->albedo]->Bind(0);
                albedo = true;
            }
            if (mat->normal >= 0 && static_cast<size_t>(mat->normal) < textures.size() && textures[mat->normal])
            {
                textures[mat->normal]->Bind(1);
                normal = true;
            }
            if (mat->metallicRoughness >= 0 && static_cast<size_t>(mat->metallicRoughness) < textures.size() && textures[mat->metallicRoughness])
            {
                textures[mat->metallicRoughness]->Bind(2);
                roughness = true;
            }
            if (mat->emissive >= 0 && static_cast<size_t>(mat->emissive) < textures.size() && textures[mat->emissive])
            {
                textures[mat->emissive]->Bind(3);
                emissive = true;
            }
            if (mat->ao >= 0 && static_cast<size_t>(mat->ao) < textures.size() && textures[mat->ao])
            {
                textures[mat->ao]->Bind(4);
                ao = true;
            }

            Forward_Program_->SetUniform("uHasAlbedo", albedo);
            Forward_Program_->SetUniform("uHasNormal", normal);
            Forward_Program_->SetUniform("uHasRoughness", roughness);
            Forward_Program_->SetUniform("uHasMetallic", roughness);
            Forward_Program_->SetUniform("uHasEmissive", emissive);
            Forward_Program_->SetUniform("uHasAO", ao);


            Forward_Program_->SetUniform("uDiffuseTexture", 0);
            Forward_Program_->SetUniform("uNormalTexture", 1);
            Forward_Program_->SetUniform("uRoughnessTexture", 2);
            Forward_Program_->SetUniform("uMetallicTexture", 2);
            Forward_Program_->SetUniform("uEmissiveTexture", 3);
            Forward_Program_->SetUniform("uAOTexture", 4);

            glBindVertexArray(transparent.submesh->VAO_);
            glDrawElements(GL_TRIANGLES, transparent.submesh->index_count_, GL_UNSIGNED_INT, nullptr);
        }
        firstLight = false;
    }

    glBindVertexArray(0);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}


void ForwardDeferredRendering::Render(RenderContex& render)
{
    int height = render.final_viewport.GetHeight();
    int width = render.final_viewport.GetWidth();

    if (G_Buffer_->GetHeight() != height || G_Buffer_->GetWidth() != width) {
        G_Buffer_->Resize(width, height);
        Light_Buffer_->Resize(width, height);
    }

    render_queue_ = GetGeometry(render);
    RenderOpaque(render);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, G_Buffer_->GetHandle());
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, render.final_viewport.GetHandle());
    glBlitFramebuffer(
        0, 0, width, height,
        0, 0, width, height,
        GL_DEPTH_BUFFER_BIT,
        GL_NEAREST
    );
    RenderTransparent(render);

}




inline float DistanceToCamera(const glm::vec3& pos, const glm::vec3& camPos)
{
    return glm::length(camPos - pos);
}


void GetGeometryNode(
    Model* model,
    size_t nodeIndex,
    const glm::mat4& parentMatrix,
    RenderQueue& queue,
    const glm::vec3& cameraPosition)
{
    const auto& node = model->hierarchy[nodeIndex];
    glm::mat4 globalMatrix = parentMatrix * node.localMatrix;

    if (node.meshIndex >= 0 &&
        static_cast<size_t>(node.meshIndex) < model->mesh.size())
    {
        auto& mesh = model->mesh[node.meshIndex];
        glm::vec3 position = glm::vec3(globalMatrix[3]);
        float distance = DistanceToCamera(position, cameraPosition);

        for (auto& subMesh : mesh.meshes)
        {
            if (subMesh.material_id < 0 ||
                static_cast<size_t>(subMesh.material_id) >= model->material.size())
                continue;

            auto& material = model->material[subMesh.material_id];

            RenderItem item{ model, &subMesh, globalMatrix, distance };

            switch (material.alphaMode)
            {
            case AlphaMode::Opaque:
            case AlphaMode::Mask:
                queue.opaque.push_back(item);
                break;
            case AlphaMode::Blend:
                queue.transparent.push_back(item);
                break;
            }
        }
    }

    for (size_t child : node.children)
    {
        GetGeometryNode(model, child, globalMatrix, queue, cameraPosition);
    }
}
RenderQueue ForwardDeferredRendering::GetGeometry(RenderContex& render)
{
    RenderQueue queue;
    auto transforms = render.ecs->GetContainer<TransformComponent>();
    auto materials = render.ecs->GetContainer<MaterialComponent>();
    auto meshes = render.ecs->GetContainer<MeshComponent>();

    auto transformIt = transforms.begin();
    auto materialIt = materials.begin();
    auto meshIt = meshes.begin();

    for (; transformIt != transforms.end() &&
        materialIt != materials.end() &&
        meshIt != meshes.end();
        ++transformIt, ++materialIt, ++meshIt)
    {
        if (!*transformIt || !*materialIt || !*meshIt)
            continue;

        TransformComponent* transform = *transformIt;
        MaterialComponent* material = *materialIt;
        MeshComponent* mesh = *meshIt;

        if (!mesh->IsValid())
            continue;

        Model* model = mesh->GetModel();
        glm::mat4 entity_matrix = transform->GetWorldMatrix(*render.ecs);

        for (size_t root : model->roots)
        {
            GetGeometryNode(
                model,
                root,
                entity_matrix,
                queue,
                render.cam_pos
            );
        }
    }

    std::sort(
        queue.transparent.begin(),
        queue.transparent.end(),
        [](const RenderItem& a, const RenderItem& b)
        {
            return a.distance > b.distance;
        }
    );

    return queue;
}

void ForwardDeferredRendering::RenderGBuffer(RenderContex& render)
{
    G_Buffer_Program_->UseProgram();

    int height = render.final_viewport.GetHeight();
    int width = render.final_viewport.GetWidth();

    float aspect = static_cast<float>(width) / static_cast<float>(height);
    G_Buffer_Program_->SetUniform("uView", render.view);
    G_Buffer_Program_->SetUniform("uProjection", render.proj);
    G_Buffer_Program_->SetUniform("uRoughness", 0.3f);
    G_Buffer_Program_->SetUniform("uMetallic", 0.5f);
    G_Buffer_Program_->SetUniform("uAO", 1.0f);


    for (auto& opaque : render_queue_.opaque) {
     
        G_Buffer_Program_->SetUniform("uModel", opaque.transform);

        bool albedo = false;
        bool normal = false;
        bool roughness = false;
        bool metallic = false;
        bool emisive = false;
        bool ao = false;

        if (opaque.submesh->material_id >= 0 && static_cast<size_t>(opaque.submesh->material_id) < opaque.model->material.size()) {
            Material* mat = &opaque.model->material[opaque.submesh->material_id];

            G_Buffer_Program_->SetUniform("uColor", mat->baseColorFactor);
            G_Buffer_Program_->SetUniform("uMetallic", mat->metallicFactor);
            G_Buffer_Program_->SetUniform("uRoughness", mat->roughnessFactor);

            if (mat->albedo >= 0 && opaque.model->textures[mat->albedo]) {
                opaque.model->textures[mat->albedo]->Bind(0);
                albedo = true;
            }

            if (mat->normal >= 0 && opaque.model->textures[mat->normal]) {
                opaque.model->textures[mat->normal]->Bind(1);
                normal = true;
            }

            if (mat->metallicRoughness >= 0 && opaque.model->textures[mat->metallicRoughness]) {
                opaque.model->textures[mat->metallicRoughness]->Bind(2);
                roughness = true;
                metallic = true;
            }

            if (mat->emissive >= 0 && opaque.model->textures[mat->emissive]) {
                opaque.model->textures[mat->emissive]->Bind(3);
                emisive = true;
            }


            if (mat->ao >= 0 && opaque.model->textures[mat->ao]) {
                opaque.model->textures[mat->ao]->Bind(4);
                ao = true;
            }
        }

        G_Buffer_Program_->SetUniform("uHasAlbedo", albedo);
        G_Buffer_Program_->SetUniform("uHasNormal", normal);
        G_Buffer_Program_->SetUniform("uHasRoughness", roughness);
        G_Buffer_Program_->SetUniform("uHasMetallic", metallic);
        G_Buffer_Program_->SetUniform("uHasEmissive", emisive);
        G_Buffer_Program_->SetUniform("uHasAO", ao);

        G_Buffer_Program_->SetUniform("uDiffuseTexture", 0);
        G_Buffer_Program_->SetUniform("uNormalTexture", 1);
        G_Buffer_Program_->SetUniform("uRoughnessTexture", 2);
        G_Buffer_Program_->SetUniform("uMetallicTexture", 2);
        G_Buffer_Program_->SetUniform("uEmissiveTexture", 3);
        G_Buffer_Program_->SetUniform("uAOTexture", 4);

        glBindVertexArray(opaque.submesh->VAO_);
        glDrawElements(GL_TRIANGLES, opaque.submesh->index_count_, GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);

    }
}

void ForwardDeferredRendering::RenderLights(RenderContex& render)
{

    Light_Program_->UseProgram();

    glBindTextureUnit(1, G_Buffer_->GetAlbedoTexture_());
    glBindTextureUnit(2, G_Buffer_->GetNormalTexture());
    glBindTextureUnit(3, G_Buffer_->GetMaterialTexture());
    glBindTextureUnit(4, G_Buffer_->GetDepthTexture());


    Light_Program_->SetUniform("gDiffuse", 1);
    Light_Program_->SetUniform("gNormal", 2);
    Light_Program_->SetUniform("gMaterial", 3);
    Light_Program_->SetUniform("gDepth", 4);

    int height = render.final_viewport.GetHeight();
    int width = render.final_viewport.GetWidth();


    float aspect = static_cast<float>(width) / static_cast<float>(height);
    Light_Program_->SetUniform("UInverseProjection", glm::inverse(render.proj));
    Light_Program_->SetUniform("uInverseView", glm::inverse(render.view));
    Light_Program_->SetUniform("uCamPos", render.cam_pos);


    Light_Buffer_->Bind();
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    Light_Program_->SetUniform("uResolve", false);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    //Multipass
    glDisable(GL_DEPTH_TEST);
    auto lights_container = render.ecs->GetContainer<LightComponent>();
    auto transform_container = render.ecs->GetContainer<TransformComponent>();

    auto light_begin = lights_container.begin();
    auto transform_begin = transform_container.begin();

    bool first = true;
    for (light_begin, transform_begin; light_begin != lights_container.end() && transform_begin != transform_container.end(); ++light_begin, ++transform_begin) {
        if (!*light_begin || !*transform_begin)continue;
        LightComponent* light = *light_begin;
        TransformComponent* transform = *transform_begin;

        // A single depth texture supports directional and spot lights.
        const bool shadows = light->cast_shadows && light->type_ != LightType::Point_Light;
        glm::mat4 lightSpace(1.f);
        if (shadows) {
            Shadow_Buffer_->Bind();
            glEnable(GL_DEPTH_TEST);
            glDepthFunc(GL_LESS);
            glDepthMask(GL_TRUE);
            glClearDepth(1.0);
            glClear(GL_DEPTH_BUFFER_BIT);
            glDisable(GL_CULL_FACE);
            lightSpace = shadow_render_->RenderShadowInfo(render, light, transform);
            glEnable(GL_CULL_FACE);
            glCullFace(GL_BACK);
            Shadow_Buffer_->Unbind();
            glDisable(GL_DEPTH_TEST);
        }
        Light_Program_->UseProgram();
        glBindTextureUnit(5, Shadow_Buffer_->GetDepthTexture());
        Light_Program_->SetUniform("gShadow", 5);
        Light_Program_->SetUniform("uShadows", shadows);
        Light_Program_->SetUniform("uLightSpaceMatrix", lightSpace);

        //Light Info
        SetLightUniforms(Light_Program_.get(), light);
        glm::mat4 world = transform->GetWorldMatrix(*render.ecs);
        glm::vec3 position = glm::vec3(world[3]);

        Light_Program_->SetUniform("light_pos", position);
        Light_Program_->SetUniform("uFirstPass", first);

        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
        first = false;
    }
    glDisable(GL_BLEND);
    Light_Buffer_->Unbind();
    glBindTextureUnit(0, Light_Buffer_->GetLightTexture());
    Light_Program_->SetUniform("uLighting", 0);
    Light_Program_->SetUniform("uResolve", true);
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);


}


void ForwardDeferredRendering::SetLightUniforms(Program* program,LightComponent* light) {
    program->SetUniform("light_dirr", light->direction);
    program->SetUniform("light_color", light->color);
    program->SetUniform("light_intensity", light->intensity);
    program->SetUniform("light_radius", light->radius);
    program->SetUniform("light_outerCutoff", light->outerCutoff);
    program->SetUniform("light_innerCutoff", light->inerCutoff);
    program->SetUniform("light_type", static_cast<int>(light->type_));
}

ForwardDeferredRendering::~ForwardDeferredRendering() {
    const GLuint buffers[] = {VBO, EBO};
    glDeleteBuffers(sizeof(buffers) / sizeof(buffers[0]), buffers);
    glDeleteVertexArrays(1, &VAO);
}
