#include "Motor/common/editor/editor_styles.h"

#include <imgui.h>
#include <imgui_internal.h>   // DockBuilder

namespace EditorUI
{
    static ImVec4 Rgb(int r, int g, int b, float a = 1.0f)
    {
        return ImVec4(r / 255.0f, g / 255.0f, b / 255.0f, a);
    }

    void ApplyTheme(const char* fontPath, float fontSize)
    {
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        io.ConfigWindowsMoveFromTitleBarOnly = true;

        if (fontPath)
            io.Fonts->AddFontFromFileTTF(fontPath, fontSize);

        ImGuiStyle& s = ImGui::GetStyle();
        ImGui::StyleColorsDark();

        s.WindowPadding = ImVec2(10, 10);
        s.FramePadding = ImVec2(8, 5);
        s.ItemSpacing = ImVec2(8, 6);
        s.CellPadding = ImVec2(6, 3);
        s.IndentSpacing = 16.0f;
        s.ScrollbarSize = 12.0f;
        s.WindowBorderSize = 1.0f;
        s.FrameBorderSize = 0.0f;
        s.WindowRounding = 6.0f;
        s.ChildRounding = 6.0f;
        s.FrameRounding = 4.0f;
        s.PopupRounding = 6.0f;
        s.GrabRounding = 4.0f;
        s.TabRounding = 4.0f;
        s.ScrollbarRounding = 8.0f;

        const ImVec4 bg = Rgb(24, 25, 28);
        const ImVec4 panel = Rgb(31, 32, 36);
        const ImVec4 frame = Rgb(44, 46, 52);
        const ImVec4 hover = Rgb(56, 59, 67);
        const ImVec4 active = Rgb(66, 70, 80);
        const ImVec4 accent = Rgb(76, 141, 255);
        const ImVec4 border = Rgb(14, 15, 17);

        ImVec4* c = s.Colors;
        c[ImGuiCol_Text] = Rgb(222, 224, 228);
        c[ImGuiCol_TextDisabled] = Rgb(125, 129, 138);
        c[ImGuiCol_WindowBg] = panel;
        c[ImGuiCol_PopupBg] = panel;
        c[ImGuiCol_Border] = border;
        c[ImGuiCol_FrameBg] = frame;
        c[ImGuiCol_FrameBgHovered] = hover;
        c[ImGuiCol_FrameBgActive] = active;
        c[ImGuiCol_TitleBg] = bg;
        c[ImGuiCol_TitleBgActive] = bg;
        c[ImGuiCol_TitleBgCollapsed] = bg;
        c[ImGuiCol_MenuBarBg] = bg;
        c[ImGuiCol_Button] = frame;
        c[ImGuiCol_ButtonHovered] = hover;
        c[ImGuiCol_ButtonActive] = active;
        c[ImGuiCol_Header] = frame;
        c[ImGuiCol_HeaderHovered] = hover;
        c[ImGuiCol_HeaderActive] = active;
        c[ImGuiCol_CheckMark] = accent;
        c[ImGuiCol_SliderGrab] = accent;
        c[ImGuiCol_SliderGrabActive] = accent;
        c[ImGuiCol_Separator] = border;
        c[ImGuiCol_SeparatorHovered] = accent;
        c[ImGuiCol_SeparatorActive] = accent;
        c[ImGuiCol_Tab] = bg;
        c[ImGuiCol_TabHovered] = hover;
        c[ImGuiCol_TabSelected] = panel;
        c[ImGuiCol_TabDimmed] = bg;
        c[ImGuiCol_TabDimmedSelected] = panel;
        c[ImGuiCol_DockingPreview] = ImVec4(accent.x, accent.y, accent.z, 0.5f);
        c[ImGuiCol_DockingEmptyBg] = bg;
        c[ImGuiCol_DragDropTarget] = accent;
    }

    static void BuildDefaultLayout(ImGuiID root)
    {
        ImGui::DockBuilderRemoveNode(root);
        ImGui::DockBuilderAddNode(root, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(root, ImGui::GetMainViewport()->WorkSize);

        ImGuiID center = root;
        ImGuiID top = ImGui::DockBuilderSplitNode(center, ImGuiDir_Up, 0.07f, nullptr, &center);
        ImGuiID right = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.24f, nullptr, &center);
        ImGuiID left = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, 0.22f, nullptr, &center);
        ImGuiID bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, 0.28f, nullptr, &center);

        ImGui::DockBuilderDockWindow("Toolbar", top);
        ImGui::DockBuilderDockWindow("Inspector", right);
        ImGui::DockBuilderDockWindow("Hierarchy", left);
        ImGui::DockBuilderDockWindow("Content Browser", bottom);
        ImGui::DockBuilderDockWindow("Viewport", center);

        if (ImGuiDockNode* node = ImGui::DockBuilderGetNode(top))
            node->LocalFlags |= ImGuiDockNodeFlags_NoTabBar;

        ImGui::DockBuilderFinish(root);
    }

    void BeginFrame()
    {
        const ImGuiID root = ImGui::GetID("EditorDockspace");
        // Solo la primera vez: después se respeta el layout guardado en imgui.ini
        if (ImGui::DockBuilderGetNode(root) == nullptr)
            BuildDefaultLayout(root);

#if IMGUI_VERSION_NUM >= 19110
        ImGui::DockSpaceOverViewport(root);
#else
        ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->WorkPos);
        ImGui::SetNextWindowSize(vp->WorkSize);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::Begin("##DockHost", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus);
        ImGui::PopStyleVar();
        ImGui::DockSpace(root);
        ImGui::End();
#endif
    }
}