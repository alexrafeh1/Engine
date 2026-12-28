#ifndef __PARTICLE_RENDERER_H__
#define __PARTICLE_RENDERER_H__ 1


#include "Motor/common/interface/render_interface.h"
#include "Motor/common/dev/program.h"
#include "Motor/common/components/particle_component.h"
#include "Motor/common/components/transform_component.h"


class ParticleRenderer : public RenderInterface {
public:
	ParticleRenderer(std::shared_ptr<Program> program);
	virtual void Render(RenderContex& render) override;

private:
	std::shared_ptr<Program> program_;

	GLuint VAO_ = 0;
	GLuint quadVBO_ = 0;
	GLuint EBO_ = 0;
	GLuint instanceVBO_;

	GLuint positionVBO_;
	GLuint colorVBO_;
	GLuint sizeVBO_;
};

#endif // !__PARTICLE_RENDERER_H__
