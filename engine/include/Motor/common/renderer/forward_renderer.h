#ifndef __FORWARD_RENDERER_H__ 
#define __FORWARD_RENDERER_H__ 1

#include "Motor/common/components/light_component.h"
#include "Motor/common/interface/render_interface.h"
#include "Motor/common/dev/program.h"
#include "Motor/common/renderer/shadow_renderer.h"


class TransformComponent;
class MaterialComponent;
class MeshComponent;


struct RenderFromDistance {
	TransformComponent* transform = nullptr;
	MaterialComponent* material = nullptr;
	MeshComponent* mesh = nullptr;

	float distance = 0.0f;
};



class ForwardRendering : public RenderInterface {
public:
	ForwardRendering(std::shared_ptr<Program> program, std::shared_ptr<Program> shadow);
	virtual void Render(RenderContex& render) override;

private:

	std::vector<RenderFromDistance> GetGeometry(RenderContex& render);
	void RenderGeometry(RenderContex& render);
	void SetLightUniforms(LightComponent* light);
	void RenderNode(class Model* model, size_t nodeIndex, const glm::mat4& parentMatrix);

	std::unique_ptr<Framebuffer> shadow_buffer_;


	std::shared_ptr<Program> lights_program_;
	std::unique_ptr<ShadowRenderer> shadow_render_;

};

#endif // !__FORWARD_RENDERER_H__ 
