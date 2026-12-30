#include "Motor/common/renderer/post_process_renderer.h"
#include "Motor/common/components/post_process_component.h"



PostProcess::PostProcess()
{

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

void PostProcess::Render(RenderContex& render)
{
    auto post_process_container = render.ecs->GetContainer<PostProcessComponent>();
    auto post_process_begin = post_process_container.begin();

    for (post_process_begin; post_process_begin != post_process_container.end(); ++post_process_begin) {
        if (!*post_process_begin)continue;

        PostProcessComponent* post_process = *post_process_begin;



    }

}
PostProcess::~PostProcess() {
    const GLuint buffers[] = {VBO, EBO};
    glDeleteBuffers(sizeof(buffers) / sizeof(buffers[0]), buffers);
    glDeleteVertexArrays(1, &VAO);
}
