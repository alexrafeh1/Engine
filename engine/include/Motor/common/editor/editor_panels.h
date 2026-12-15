#ifndef __EDITOR_PANELS_H__
#define __EDITOR_PANELS_H__ 1

class Scene;
class Framebuffer;
class Window;

#include "Motor/common/components/transform_component.h"

enum class EditorState
{
	Edit,
	Playing,
	Paused
};

struct EditorContext
{
	Scene& scene;
	unsigned int viewport_framebuffer;
	Framebuffer& framebuffer_o;
	Window& window;
	size_t& selected_entity;

	EditorState& state;
	bool& showColliders;
	bool& showGrid;
	int gizmoOperation = 0;
};




class IEditorPanels {
public:
	virtual ~IEditorPanels() = default;
	virtual void DrawPanel(EditorContext& editor_ctx) = 0;
};



class HierarchyPanel : public IEditorPanels {
public:
	virtual void DrawPanel(EditorContext& editor_ctx) override;
};

class ContentBrowserPanel : public IEditorPanels
{
public:
	virtual void DrawPanel(EditorContext& editor_ctx) override;

};


class ViewportPanel : public IEditorPanels {
public:
	virtual void DrawPanel(EditorContext& editor_ctx) override;
};

class ComponentsPanel : public IEditorPanels {
public:
	virtual void DrawPanel(EditorContext& editor_ctx) override;
};

class ToolbarPanel : public IEditorPanels {
public:
	virtual void DrawPanel(EditorContext& editor_ctx) override;
};


#endif // !__EDITOR_PANELS_H__
