#ifndef MOTOR_RENDER_QUEUE_H
#define MOTOR_RENDER_QUEUE_H

#include <glm/glm.hpp>
#include <vector>

struct Model;
struct GPUSubMesh;

struct RenderItem {
    Model* model;
    GPUSubMesh* submesh;
    glm::mat4 transform;
    float distance;
};

struct RenderQueue {
    std::vector<RenderItem> opaque;
    std::vector<RenderItem> transparent;
};

#endif
