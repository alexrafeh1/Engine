#ifndef __SHADOW_RENDERER_H__
#define __SHADOW_RENDERER_H__ 1

#include "Motor/common/interface/render_interface.h"
#include "Motor/common/dev/program.h"
#include "Motor/common/dev/frame_buffer.h"
#include "Motor/common/renderer/render_queue.h"
#include "Motor/common/renderer/shadow_projection.h"

class TransformComponent;
struct LightComponent;

class ShadowRenderer{
public:

	ShadowRenderer(std::shared_ptr<Program> shadow_program);
    ~ShadowRenderer() = default;

    ShadowProjection RenderShadowInfo(RenderContex& render, const LightComponent& light,
        TransformComponent& transform, int resolution, const std::vector<RenderItem>& casters);

private:
    std::shared_ptr<Program> shadow_program_;
};

#endif // !__SHADOW_RENDERER_H__
