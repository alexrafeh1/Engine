#ifndef __FORWAR_DEFERRED_RENDERER_H__ 
#define __FORWAR_DEFERRED_RENDERER_H__ 1

#include "Motor/common/components/light_component.h"
#include "Motor/common/interface/render_interface.h"
#include "Motor/common/renderer/shadow_renderer.h"
#include "Motor/common/dev/program.h"


class TransformComponent;
class MaterialComponent;
class MeshComponent;


struct RenderItem {
	struct Model* model;
	struct GPUSubMesh* submesh;
	glm::mat4 transform;
	float distance;
};

struct RenderQueue
{
	std::vector<RenderItem> opaque;
	std::vector<RenderItem> transparent;
};


class ForwardDeferredRendering : public RenderInterface {
public:

	ForwardDeferredRendering(std::shared_ptr<Program> buffer_program, std::shared_ptr<Program> light_program, std::shared_ptr<Program> SSR_program, std::shared_ptr<Program> Shadow_Program);
	~ForwardDeferredRendering() override;
    ForwardDeferredRendering(const ForwardDeferredRendering&) = delete;
    ForwardDeferredRendering& operator=(const ForwardDeferredRendering&) = delete;
    virtual void Render(RenderContex& render) override;

private:
	RenderQueue GetGeometry(RenderContex& render);
	void RenderOpaque(RenderContex& render);
	void RenderTransparent(RenderContex& render);



	void RenderGBuffer(RenderContex& render);
	void RenderLights(RenderContex& render);
	void SetLightUniforms(Program* program,LightComponent* light);
	void RenderNode(struct Model* model, size_t nodeIndex, const glm::mat4& parentMatrix);

	void RenderSSR(RenderContex& render);

	std::unique_ptr<Framebuffer> G_Buffer_;
	std::unique_ptr<Framebuffer> Light_Buffer_;
	std::unique_ptr<Framebuffer> Shadow_Buffer_;

	std::shared_ptr<Program> G_Buffer_Program_;
	std::shared_ptr<Program> Light_Program_;
	std::shared_ptr<Program> Forward_Program_;

	std::unique_ptr<ShadowRenderer> shadow_render_;

	RenderQueue render_queue_;
	GLuint VAO = 0, VBO = 0, EBO = 0;
};

#endif // !__FORWAR_DEFERRED_RENDERER_H__ 