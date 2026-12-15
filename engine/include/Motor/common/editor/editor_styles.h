
#pragma once

namespace EditorUI
{
    // Llamar una vez, después de ImGui::CreateContext() y antes del primer frame.
    void ApplyTheme(const char* fontPath = nullptr, float fontSize = 17.0f);

    // Llamar cada frame, después de ImGui::NewFrame() y antes de dibujar los paneles.
    void BeginFrame();
}
