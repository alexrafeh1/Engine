#ifndef __POST_PROCESS_RENDERED_H__ 
#define __POST_PROCESS_RENDERED_H__ 1

#include "Motor/common/components/light_component.h"
#include "Motor/common/interface/render_interface.h"
#include "Motor/common/dev/program.h"


class PostProcess : public RenderInterface {
public:

	PostProcess();
	~PostProcess() override;
    PostProcess(const PostProcess&) = delete;
    PostProcess& operator=(const PostProcess&) = delete;
    virtual void Render(RenderContex& render) override;

private:

	GLuint VAO = 0, VBO = 0, EBO = 0;
};

#endif // !__POST_PROCESS_RENDERED_H__ 
