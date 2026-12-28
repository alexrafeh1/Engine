#include "Motor/common/renderer/particle_renderer.h"
#include "Motor/common/renderer/deferred_renderer.h"


ParticleRenderer::ParticleRenderer(std::shared_ptr<Program> program): program_(std::move(program)){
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

    glCreateVertexArrays(1, &VAO);

    glCreateBuffers(1, &QuadVBO);
    glCreateBuffers(1, &EBO);
    glCreateBuffers(1, &InstanceVBO);

    glNamedBufferData(QuadVBO,sizeof(vertices),vertices, GL_STATIC_DRAW);

    glNamedBufferData(EBO,sizeof(indices),indices,GL_STATIC_DRAW);

    glNamedBufferData(InstanceVBO ,0,nullptr,GL_STREAM_DRAW);

    glVertexArrayVertexBuffer(VAO, 0, QuadVBO, 0, 4 * sizeof(float));

    glVertexArrayElementBuffer(VAO, EBO);

    glEnableVertexArrayAttrib(VAO, 0);
    glVertexArrayAttribFormat(VAO, 0, 2, GL_FLOAT, GL_FALSE, 0);
    glVertexArrayAttribBinding(VAO, 0, 0);

    glEnableVertexArrayAttrib(VAO, 1);
    glVertexArrayAttribFormat( VAO, 1, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float));
    glVertexArrayAttribBinding(VAO, 1, 0);

    glVertexArrayVertexBuffer(VAO, 1, InstanceVBO, 0, sizeof(glm::vec3));
    glEnableVertexArrayAttrib(VAO, 2);
    glVertexArrayAttribFormat(VAO, 2, 3, GL_FLOAT, GL_FALSE, 0);
    glVertexArrayAttribBinding(VAO, 2, 1);
    glVertexArrayBindingDivisor(VAO, 1, 1);



}

void ParticleRenderer::Render(RenderContex& render)
{

    render.final_viewport.Bind();

	auto particle_container = render.ecs->GetContainer<ParticleComponent>();
    auto transform_container = render.ecs->GetContainer<TransformComponent>();

    auto particle_begin = particle_container.begin();
    auto transform_begin = transform_container.begin();
	
    program_->UseProgram();


    int height = render.final_viewport.GetHeight();
    int width = render.final_viewport.GetWidth();
    glViewport(0, 0, width, height);
    glEnable(GL_DEPTH_TEST);
    glBindVertexArray(VAO);

	for (; particle_begin != particle_container.end() && transform_begin != transform_container.end(); ++particle_begin,++transform_begin) {
		if (!*particle_begin || !*transform_begin)continue;
		ParticleComponent* particle = *particle_begin;
        TransformComponent* transform = *transform_begin;

        glm::mat4 entityMatrix = transform->GetWorldMatrix(*render.ecs);

        program_->SetUniform("uModel", entityMatrix);
        program_->SetUniform("uView", render.cam.GetViewMatrix());
        float aspect = static_cast<float>(width) / static_cast<float>(height);
        program_->SetUniform("uProjection", render.cam.GetProjectionMatrix(aspect));

        program_->SetUniform("particleSize", particle->GetParticleSize());

        glNamedBufferData(
            InstanceVBO,
            particle->GetAmount() * sizeof(glm::vec3),
            particle->GetPositionData(),
            GL_STREAM_DRAW
        );

        glDrawElementsInstanced(
            GL_TRIANGLES,
            6,
            GL_UNSIGNED_INT,
            nullptr,
            static_cast<GLsizei>(particle->GetAmount())
        );

        glBindVertexArray(0);

	}

    render.final_viewport.Unbind();
}
