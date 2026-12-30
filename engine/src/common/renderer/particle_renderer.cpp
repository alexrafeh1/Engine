#include "Motor/common/renderer/particle_renderer.h"

ParticleRenderer::ParticleRenderer(std::shared_ptr<Program> program)
    : program_(std::move(program))
{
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
    glCreateVertexArrays(1, &VAO_);
    glCreateBuffers(1, &quadVBO_);
    glCreateBuffers(1, &EBO_);


    glNamedBufferData(quadVBO_, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glNamedBufferData(EBO_, sizeof(indices), indices, GL_STATIC_DRAW);

    // Quad: binding 0
    glVertexArrayVertexBuffer(VAO_, 0, quadVBO_, 0, 4 * sizeof(float));
    glVertexArrayElementBuffer(VAO_, EBO_);

    // Position del vértice: location 0
    glEnableVertexArrayAttrib(VAO_, 0);
    glVertexArrayAttribFormat(VAO_, 0, 2, GL_FLOAT, GL_FALSE, 0);
    glVertexArrayAttribBinding(VAO_, 0, 0);

    // UV: location 1
    glEnableVertexArrayAttrib(VAO_, 1);
    glVertexArrayAttribFormat(VAO_, 1, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float));
    glVertexArrayAttribBinding(VAO_, 1, 0);

    glCreateBuffers(1, &positionVBO_);
    glCreateBuffers(1, &colorVBO_);
    glCreateBuffers(1, &sizeVBO_);

    glNamedBufferData(positionVBO_, 0, nullptr, GL_STREAM_DRAW);
    glNamedBufferData(colorVBO_, 0, nullptr, GL_STREAM_DRAW);
    glNamedBufferData(sizeVBO_, 0, nullptr, GL_STREAM_DRAW);

    // Position
    glVertexArrayVertexBuffer(VAO_, 1, positionVBO_, 0, sizeof(glm::vec3));
    glEnableVertexArrayAttrib(VAO_, 2);
    glVertexArrayAttribFormat(VAO_, 2, 3, GL_FLOAT, GL_FALSE, 0);
    glVertexArrayAttribBinding(VAO_, 2, 1);

    // Color
    glVertexArrayVertexBuffer(VAO_, 2, colorVBO_, 0, sizeof(glm::vec3));
    glEnableVertexArrayAttrib(VAO_, 3);
    glVertexArrayAttribFormat(VAO_, 3, 3, GL_FLOAT, GL_FALSE, 0);

    glVertexArrayAttribBinding(VAO_, 3, 2);
    // Size
    glVertexArrayVertexBuffer(VAO_, 3, sizeVBO_, 0, sizeof(float));
    glEnableVertexArrayAttrib(VAO_, 4);
    glVertexArrayAttribFormat(VAO_, 4, 1, GL_FLOAT, GL_FALSE, 0);
    glVertexArrayAttribBinding(VAO_, 4, 3);

    glVertexArrayBindingDivisor(VAO_, 1, 1);
    glVertexArrayBindingDivisor(VAO_, 2, 1);
    glVertexArrayBindingDivisor(VAO_, 3, 1);
}


void ParticleRenderer::Render(RenderContex& render)
{
    auto particle_container = render.ecs->GetContainer<ParticleComponent>();
    auto transform_container = render.ecs->GetContainer<TransformComponent>();

    auto particle_it = particle_container.begin();
    auto transform_it = transform_container.begin();

    int height = render.final_viewport.GetHeight();
    int width = render.final_viewport.GetWidth();

    float aspect = static_cast<float>(width) / static_cast<float>(height);

    program_->UseProgram();
    program_->SetUniform("uView", render.view);
    program_->SetUniform("uProjection", render.proj);

    glm::mat4 inverseView = glm::inverse(render.view);
    glm::vec3 cameraRight = glm::vec3(inverseView[0]);
    glm::vec3 cameraUp = glm::vec3(inverseView[1]);

    program_->SetUniform("uCameraRight", cameraRight);
    program_->SetUniform("uCameraUp", cameraUp);


    for (; particle_it != particle_container.end() && transform_it != transform_container.end(); ++particle_it,++transform_it) {
        if (!*particle_it || !*transform_it)continue;
        ParticleComponent* particle = *particle_it;
        TransformComponent* transform = *transform_it;

        const auto count = particle->GetRenderInfo().posision.size();
        if (!count) continue;
        glNamedBufferData(positionVBO_, count * sizeof(glm::vec3), particle->GetRenderInfo().posision.data(), GL_STREAM_DRAW);
        glNamedBufferData(colorVBO_, count * sizeof(glm::vec3), particle->GetRenderInfo().color.data(), GL_STREAM_DRAW);
        glNamedBufferData(sizeVBO_, count * sizeof(float), particle->GetRenderInfo().size.data(), GL_STREAM_DRAW);

        program_->SetUniform("uModel", transform->GetWorldMatrix(*render.ecs));
       
       glBindVertexArray(VAO_);
       glDrawElementsInstanced(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr, static_cast<GLsizei>(count));

    }

    glBindVertexArray(0);


}

ParticleRenderer::~ParticleRenderer() {
    const GLuint buffers[] = {quadVBO_, EBO_, positionVBO_, colorVBO_, sizeVBO_};
    glDeleteBuffers(sizeof(buffers) / sizeof(buffers[0]), buffers);
    glDeleteVertexArrays(1, &VAO_);
}
