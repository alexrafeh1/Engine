#ifndef __RENDER_INTERFACE_H__
#define __RENDER_INTERFACE_H__ 1

#include "Motor/common/dev/camera.h"
#include "Motor/common/manager/ecs_manager.h"
#include <glad/gl.h>
#include "Motor/common/dev/frame_buffer.h"

struct ShadowMap
{
	Framebuffer framebuffer;
	glm::mat4 light_space_matrix{ 1.0f };
};

struct RenderContex
{
	std::vector<ShadowMap> shadows;
	ECSManager* ecs = nullptr;
	glm::mat4 proj;
	glm::mat4 view;
	glm::vec3 cam_pos;
	Framebuffer& final_viewport;
};

class RenderInterface {
public:

	virtual ~RenderInterface() = default;

	virtual void Render(RenderContex& context) = 0;
};

#endif // !__RENDER_INTERFACE_H__
