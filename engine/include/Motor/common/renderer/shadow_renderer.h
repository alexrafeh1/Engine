#ifndef __SHADOW_RENDERER_H__
#define __SHADOW_RENDERER_H__ 1

#include "Motor/common/interface/render_interface.h"
#include "Motor/common/dev/program.h"
#include "Motor/common/dev/frame_buffer.h"

class TransformComponent;
class LightComponent;

class ShadowRenderer{
public:

	ShadowRenderer(std::shared_ptr<Program> shadow_program);
    ~ShadowRenderer() = default;

     glm::mat4 RenderShadowInfo(RenderContex& render, LightComponent* light, TransformComponent* transform);
     glm::mat4 GetLightMatrix(RenderContex& render, LightComponent* light, TransformComponent* transform);

private:
    std::shared_ptr<Program> shadow_program_;
};

#endif // !__SHADOW_RENDERER_H__
