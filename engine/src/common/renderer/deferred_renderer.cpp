#include "Motor/common/renderer/deferred_renderer.h"
#include "Motor/common/components/material_component.h"
#include "Motor/common/components/light_component.h"
#include "Motor/common/components/mesh_component.h"
#include "Motor/common/components/transform_component.h"
#include "Motor/common/component_data/mesh_data.h"
#include "Motor/common/components/camera_component.h"

float vertices[] = {
    -1.0f, -1.0f,     0.0f, 0.0f,
     1.0f, -1.0f,     1.0f, 0.0f,
     1.0f,  1.0f,     1.0f, 1.0f,
    -1.0f,  1.0f,     0.0f, 1.0f
};
unsigned int indices[] = {
    0, 1, 2,
    2, 3, 0
};

DefferedRendering::DefferedRendering(std::shared_ptr<Program> buffer_program, std::shared_ptr<Program> light_program, std::shared_ptr<Program> SSR_program, std::shared_ptr<Program> Shadow_Program):
    G_Buffer_Program_(buffer_program), Light_Program_(light_program),SSR_Program_(SSR_program)
{
    G_Buffer_ = std::make_unique<Framebuffer>();
    G_Buffer_->Create(1024, 1024, FramebufferTextureType::GBuffer);

    Light_Buffer_ = std::make_unique<Framebuffer>();
    Light_Buffer_->Create(1024, 1024, FramebufferTextureType::Lights);

    Shadow_Buffer_ = std::make_unique<Framebuffer>();
    Shadow_Buffer_->Create(8192, 8192, FramebufferTextureType::Shadows);

    shadow_render_ = std::make_unique<ShadowRenderer>(Shadow_Program);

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

void DefferedRendering::Render(RenderContex& render)
{
    int height = render.final_viewport.GetHeight();
    int width = render.final_viewport.GetWidth();

    if (G_Buffer_->GetHeight() != height || G_Buffer_->GetWidth() != width) {
        G_Buffer_->Resize(width, height);
    }


    G_Buffer_->Bind();
    RenderGBuffer(render);
    G_Buffer_->Unbind();

    render.final_viewport.Bind();
    RenderLights(render);

    // Copiar profundidad del G-Buffer al viewport final
    glBindFramebuffer(GL_READ_FRAMEBUFFER, G_Buffer_->GetHandle());
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, render.final_viewport.GetHandle());

    glBlitFramebuffer(
        0, 0, width, height,
        0, 0, width, height,
        GL_DEPTH_BUFFER_BIT,
        GL_NEAREST
    );

    // Dejar el framebuffer final como destino de dibujo
    glBindFramebuffer(GL_FRAMEBUFFER, render.final_viewport.GetHandle());

    render.final_viewport.Unbind();


  //  RenderSSR(render);
}


void DefferedRendering::RenderNode(Model* model,size_t nodeIndex,const glm::mat4& parentMatrix)
{
    const Hierarchy& node = model->hierarchy[nodeIndex];

    glm::mat4 globalMatrix = parentMatrix * node.localMatrix;

    if (node.meshIndex >= 0)
    {
        const Mesh& mesh = model->mesh[node.meshIndex];

        glm::mat4 finalMatrix = globalMatrix;

        G_Buffer_Program_->SetUniform("uModel", finalMatrix);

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

                if (mat->baseColorFactor.w != 1.0f)continue;

                G_Buffer_Program_->SetUniform("uColor", mat->baseColorFactor);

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


void DefferedRendering::RenderGBuffer(RenderContex& render)
{
    auto transforms = render.ecs->GetContainer<TransformComponent>();
    auto materials = render.ecs->GetContainer<MaterialComponent>();
    auto meshes = render.ecs->GetContainer<MeshComponent>();

    auto transformIt = transforms.begin();
    auto materialIt = materials.begin();
    auto meshIt = meshes.begin();

    G_Buffer_Program_->UseProgram();

    int height = render.final_viewport.GetHeight();
    int width = render.final_viewport.GetWidth();

 
    glViewport(0, 0, width, height);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    for (transformIt, materialIt, meshIt; transformIt != transforms.end() && materialIt != materials.end() && meshIt != meshes.end(); ++transformIt, ++materialIt, ++meshIt) {
        if (!*transformIt || !*materialIt || !*meshIt)
            continue;

        TransformComponent* transform = *transformIt;
        MaterialComponent* material = *materialIt;
        MeshComponent* mesh = *meshIt;

        if (!mesh->IsValid())continue;




        float aspect = static_cast<float>(width) / static_cast<float>(height);
        G_Buffer_Program_->SetUniform("uView", render.cam.GetViewMatrix());


        G_Buffer_Program_->SetUniform("uProjection", render.cam.GetProjectionMatrix(aspect));
        G_Buffer_Program_->SetUniform("uRoughness", material->GetRoughness());
        G_Buffer_Program_->SetUniform("uMetallic", material->GetMetallic());
        G_Buffer_Program_->SetUniform("uAO", material->GetAO());

        Model* model = mesh->GetModel();

        glm::mat4 entityMatrix =
            transform->GetWorldMatrix(*render.ecs);

        for (size_t root : model->roots)
        {
            RenderNode(model, root, entityMatrix);
        }
        
    }
}

void DefferedRendering::RenderLights(RenderContex& render)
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
    Light_Program_->SetUniform("UInverseProjection", glm::inverse(render.cam.GetProjectionMatrix(aspect)));
    Light_Program_->SetUniform("uInverseView", glm::inverse(render.cam.GetViewMatrix()));
    Light_Program_->SetUniform("uCamPos", render.cam.position);


    //Multipass
    glViewport(0, 0, width, height);
    glDisable(GL_DEPTH_TEST);

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);   
    glClear(GL_COLOR_BUFFER_BIT);           

    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);  
   

    auto lights_container = render.ecs->GetContainer<LightComponent>();
    auto transform_container = render.ecs->GetContainer<TransformComponent>();

    auto light_begin = lights_container.begin();
    auto transform_begin = transform_container.begin();

    bool first = true;
    for (light_begin,transform_begin ; light_begin != lights_container.end() && transform_begin != transform_container.end(); ++light_begin,++transform_begin) {
        if (!*light_begin || !*transform_begin)continue;
        LightComponent* light = *light_begin;
        TransformComponent* transform = *transform_begin;

        //Get Shadow map
        Shadow_Buffer_->Bind();
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        glDepthMask(GL_TRUE);

        glClearDepth(1.0);
        glClear(GL_DEPTH_BUFFER_BIT);

        glDisable(GL_CULL_FACE);
        glm::mat4 light_space_matrix = shadow_render_->RenderShadowInfo(render, light, transform);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);

        Shadow_Buffer_->Unbind();

        glDisable(GL_DEPTH_TEST);

        Light_Program_->UseProgram();
        //Shadow Info
        glBindTextureUnit(5,Shadow_Buffer_->GetDepthTexture());
        Light_Program_->SetUniform("gShadow", 5);
        Light_Program_->SetUniform("uLightSpaceMatrix",light_space_matrix);

        //Light Info
        SetLightUniforms(light);
        glm::mat4 world = transform->GetWorldMatrix(*render.ecs);
        glm::vec3 position = glm::vec3(world[3]);

        Light_Program_->SetUniform("light_pos", position);
        Light_Program_->SetUniform("uFirstPass", first);

        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
        first = false;
    }
    glBindVertexArray(0);
    glDisable(GL_BLEND);

 
}


void DefferedRendering::SetLightUniforms(LightComponent* light){
    Light_Program_->SetUniform("light_dirr", light->direction);
    Light_Program_->SetUniform("light_color", light->color);
    Light_Program_->SetUniform("light_intensity", light->intensity);
    Light_Program_->SetUniform("light_radius", light->radius);
    Light_Program_->SetUniform("light_outerCutoff", light->outerCutoff);
    Light_Program_->SetUniform("light_inerCutoff", light->inerCutoff);
    Light_Program_->SetUniform("light_type", static_cast<int>(light->type_));
}

void DefferedRendering::RenderSSR(RenderContex& render)
{
    SSR_Program_->UseProgram();
    glBindTextureUnit(1, Light_Buffer_->GetLightTexture());
    glBindTextureUnit(2, G_Buffer_->GetAlbedoTexture_());
    glBindTextureUnit(3, G_Buffer_->GetNormalTexture());
    glBindTextureUnit(4, G_Buffer_->GetMaterialTexture());
    glBindTextureUnit(5, G_Buffer_->GetDepthTexture());

    SSR_Program_->SetUniform("gLight",1);
    SSR_Program_->SetUniform("gDiffuse", 2);
    SSR_Program_->SetUniform("gNormal", 3);
    SSR_Program_->SetUniform("gMaterial", 4);
    SSR_Program_->SetUniform("gDepth", 5);

    SSR_Program_->SetUniform("UInverseProjection", glm::inverse(render.cam.GetProjectionMatrix(1.0f)));
    SSR_Program_->SetUniform("uProjection", render.cam.GetProjectionMatrix(1.0f));

    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}
