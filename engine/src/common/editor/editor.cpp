#include "Motor/common/editor/editor.h"
#include "Motor/common/scene/scene.h"
#include "Motor/common/dev/window.h"

#include "Motor/common/editor/editor_styles.h"



void Editor::Init(GLFWwindow* window)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    EditorUI::ApplyTheme();   // tema oscuro, docking y mover ventanas solo por el titulo

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 450");

    panels.push_back(std::make_unique<HierarchyPanel>());
    panels.push_back(std::make_unique<ViewportPanel>());
    panels.push_back(std::make_unique<ComponentsPanel>());
    panels.push_back(std::make_unique<ContentBrowserPanel>());
    panels.push_back(std::make_unique<ToolbarPanel>());

    viewport_copy_.Create(1024, 1024, FramebufferTextureType::ViewPort);
}

void Editor::BeginFrame()
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void Editor::Update(Framebuffer& framebuffer, Scene& scene, Window& window)
{
    EditorUI::BeginFrame();   // crea el dockspace y la distribucion inicial

    viewport_copy_.CopyTexture(framebuffer.GetColorTexture(),
        framebuffer.GetWidth(), framebuffer.GetHeight());

    // static: se conservan de un frame a otro
    static EditorState state = EditorState::Edit;
    static bool showColliders = true;
    static bool showGrid = true;

    EditorContext ctx{
        .scene = scene,
        .viewport_framebuffer = viewport_copy_.GetColorTexture(),
        .framebuffer_o = framebuffer,
        .window = window,
        .selected_entity = selected_entity_,
        .state = state,
        .showColliders = showColliders,
        .showGrid = showGrid
    };

    for (auto& panel : panels)
        panel->DrawPanel(ctx);
}


void Editor::Render()
{
    ImGui::Render();

    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}


void Editor::Shutdown()
{
    ImGui::DestroyPlatformWindows();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();

    ImGui::DestroyContext();
}