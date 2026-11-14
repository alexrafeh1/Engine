#ifndef __POST_PROCESS_RENDERED_H__ 
#define __POST_PROCESS_RENDERED_H__ 1

#include "Motor/common/components/light_component.h"
#include "Motor/common/interface/render_interface.h"
#include "Motor/common/dev/program.h"


class PostProcess : public RenderInterface {
public:

	PostProcess();
	virtual void Render(RenderContex& render) override;

private:

	GLuint VAO, VBO, EBO;
};

#endif // !__POST_PROCESS_RENDERED_H__ 
