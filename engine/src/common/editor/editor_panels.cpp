#include "Motor/common/editor/editor_panels.h"
#include "Motor/common/scene/scene.h"
#include "Motor/common/dev/frame_buffer.h"
#include "Motor/common/dev/window.h"

#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/matrix_decompose.hpp>


#include <imgui.h>

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace
{
    enum class Tool { Select, Move, Rotate, Scale };
    Tool gTool = Tool::Move;

    const ImVec4 kAccent(0.30f, 0.55f, 1.00f, 1.0f);

    bool ToggleButton(const char* label, bool active, const char* tooltip = nullptr)
    {
        if (active) ImGui::PushStyleColor(ImGuiCol_Button, kAccent);
        const bool clicked = ImGui::Button(label);
        if (active) ImGui::PopStyleColor();
        if (tooltip && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tooltip);
        return clicked;
    }

    std::string Lower(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }

    bool Matches(const std::string& text, const char* filter)
    {
        return Lower(text).find(Lower(filter)) != std::string::npos;
    }

    std::string FileName(const std::string& path)
    {
        const size_t slash = path.find_last_of("/\\");
        return slash == std::string::npos ? path : path.substr(slash + 1);
    }

    // ---------- Inspector: filas "etiqueta | valor" ----------
    bool BeginProperties(const char* id)
    {
        if (!ImGui::BeginTable(id, 2, ImGuiTableFlags_SizingStretchProp))
            return false;
        ImGui::TableSetupColumn("label", ImGuiTableColumnFlags_WidthStretch, 0.35f);
        ImGui::TableSetupColumn("value", ImGuiTableColumnFlags_WidthStretch, 0.65f);
        return true;
    }

    void Property(const char* label)
    {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label);
        ImGui::TableNextColumn();
        ImGui::SetNextItemWidth(-FLT_MIN);
    }

    // Vector con botones X/Y/Z de color; clic en el botón restablece el eje
    bool Vec3Control(const char* label, glm::vec3& v, float reset, float speed,
        float min = 0.0f, float max = 0.0f)
    {
        static const char* axis[3] = { "X", "Y", "Z" };
        static const ImVec4 color[3] = {
            ImVec4(0.75f, 0.22f, 0.25f, 1.0f),
            ImVec4(0.30f, 0.60f, 0.20f, 1.0f),
            ImVec4(0.18f, 0.42f, 0.80f, 1.0f)
        };

        bool changed = false;
        Property(label);
        ImGui::PushID(label);

        const float button = ImGui::GetFrameHeight();
        const float spacing = 4.0f;
        const float width = (ImGui::GetContentRegionAvail().x - 2 * spacing) / 3.0f - button;

        for (int i = 0; i < 3; ++i)
        {
            ImGui::PushID(i);
            if (i > 0) ImGui::SameLine(0.0f, spacing);

            ImGui::PushStyleColor(ImGuiCol_Button, color[i]);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color[i]);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, color[i]);
            if (ImGui::Button(axis[i], ImVec2(button, button))) { v[i] = reset; changed = true; }
            ImGui::PopStyleColor(3);

            ImGui::SameLine(0.0f, 0.0f);
            ImGui::SetNextItemWidth(std::max(width, 1.0f));
            changed |= ImGui::DragFloat("##v", &v[i], speed, min, max, "%.2f");
            ImGui::PopID();
        }

        ImGui::PopID();
        return changed;
    }

    void GizmoShortcuts()
    {
        // Con el boton derecho pulsado se asume que WASD mueve la camara
        if (!ImGui::IsWindowHovered() || ImGui::IsMouseDown(ImGuiMouseButton_Right) ||
            ImGui::GetIO().WantTextInput)
            return;

        if (ImGui::IsKeyPressed(ImGuiKey_Q)) gTool = Tool::Select;
        if (ImGui::IsKeyPressed(ImGuiKey_W)) gTool = Tool::Move;
        if (ImGui::IsKeyPressed(ImGuiKey_E)) gTool = Tool::Rotate;
        if (ImGui::IsKeyPressed(ImGuiKey_R)) gTool = Tool::Scale;
    }

    void GizmoToolbar()
    {
        if (ToggleButton("Seleccionar", gTool == Tool::Select, "Q")) gTool = Tool::Select;
        ImGui::SameLine();
        if (ToggleButton("Mover", gTool == Tool::Move, "W  (Ctrl = a saltos)")) gTool = Tool::Move;
        ImGui::SameLine();
        if (ToggleButton("Rotar", gTool == Tool::Rotate, "E  (Ctrl = a saltos)")) gTool = Tool::Rotate;
        ImGui::SameLine();
        if (ToggleButton("Escalar", gTool == Tool::Scale, "R  (Ctrl = a saltos)")) gTool = Tool::Scale;
    }

    // ---------- Gizmo ----------
    // Matriz de modelo (rotacion en grados, orden Z * Y * X)
    glm::mat4 ModelMatrix(TransformComponent* transform)
    {
        const glm::vec3 r = glm::radians(glm::vec3(transform->GetRotation()));
        glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(transform->GetPosition()));
        m = glm::rotate(m, r.z, glm::vec3(0, 0, 1));
        m = glm::rotate(m, r.y, glm::vec3(0, 1, 0));
        m = glm::rotate(m, r.x, glm::vec3(1, 0, 0));
        return glm::scale(m, glm::vec3(1.0f));
    }

    // Rayo en el mundo que pasa por un punto de la pantalla
    void ScreenRay(const glm::mat4& viewProj, const ImVec2& point, const ImVec2& pos,
        const ImVec2& size, glm::vec4& nearPoint, glm::vec4& farPoint)
    {
        const float x = 2.0f * (point.x - pos.x) / size.x - 1.0f;
        const float y = 1.0f - 2.0f * (point.y - pos.y) / size.y;
        const glm::mat4 inverse = glm::inverse(viewProj);
        nearPoint = inverse * glm::vec4(x, y, -1.0f, 1.0f);
        farPoint = inverse * glm::vec4(x, y, 1.0f, 1.0f);
        nearPoint /= nearPoint.w;
        farPoint /= farPoint.w;
    }

    // Punto donde el rayo del raton corta el plano de normal 'axis' que pasa por 'origin'
    bool HitPlane(const glm::mat4& viewProj, const ImVec2& point, const ImVec2& pos,
        const ImVec2& size, const glm::vec3& origin, int axis, glm::vec3& hit)
    {
        glm::vec4 n, f;
        ScreenRay(viewProj, point, pos, size, n, f);
        const glm::vec3 from(n), direction = glm::normalize(glm::vec3(f - n));
        if (std::abs(direction[axis]) < 0.02f)
            return false;   // plano visto de canto
        const float t = (origin[axis] - from[axis]) / direction[axis];
        hit = from + direction * t;
        return t > 0.0f;
    }

    float SegmentDistance(const ImVec2& p, const ImVec2& a, const ImVec2& b)
    {
        const float abx = b.x - a.x, aby = b.y - a.y;
        const float len2 = abx * abx + aby * aby;
        const float t = len2 > 0.0f
            ? glm::clamp(((p.x - a.x) * abx + (p.y - a.y) * aby) / len2, 0.0f, 1.0f) : 0.0f;
        const float dx = p.x - a.x - abx * t, dy = p.y - a.y - aby * t;
        return std::sqrt(dx * dx + dy * dy);
    }

    bool InsideQuad(const ImVec2& p, const ImVec2 q[4])
    {
        int positive = 0, negative = 0;
        for (int i = 0; i < 4; ++i)
        {
            const ImVec2 a = q[i], b = q[(i + 1) % 4];
            const float cross = (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
            if (cross > 0) ++positive; else ++negative;
        }
        return positive == 4 || negative == 4;
    }

    // Asas: 0-2 ejes (o anillos), 3-5 planos, 6 centro (escala uniforme)
    int    gHeld = -1;

    // Devuelve true si el raton esta sobre el gizmo (o arrastrandolo)
    bool DrawGizmo(EditorContext& ctx, const ImVec2& pos, const ImVec2& size)
    {
        static size_t    heldEntity = 0;
        static ImVec2    startMouse, startDirection;
        static glm::vec3 startValue, startHit;
        static float     startLength = 1.0f;

        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
            gHeld = -1;

        const size_t entity = ctx.selected_entity;
        if (ctx.state == EditorState::Playing || entity == INVALID_ENTITY || gTool == Tool::Select)
            return false;

        ECSManager& ecs = ctx.scene.GetECS();
        if (!ecs.HasComponent<TransformComponent>(entity))
            return false;
        TransformComponent* transform = ecs.GetComponent<TransformComponent>(entity);

        const glm::mat4 projection = ctx.scene.GetCamera().GetProjectionMatrix(size.x / size.y);
        const glm::mat4 viewProj = projection * ctx.scene.GetCamera().GetViewMatrix();
        const glm::vec3 origin = transform->GetPosition();

        const float depth = (viewProj * glm::vec4(origin, 1.0f)).w;
        if (depth <= 0.0f)
            return false;   // detras de la camara

        auto toScreen = [&](const glm::vec3& p)
            {
                const glm::vec4 c = viewProj * glm::vec4(p, 1.0f);
                const float w = std::max(c.w, 0.0001f);
                return ImVec2(pos.x + (c.x / w * 0.5f + 0.5f) * size.x,
                    pos.y + (0.5f - c.y / w * 0.5f) * size.y);
            };
        auto unit = [](int i) { glm::vec3 v(0.0f); v[i] = 1.0f; return v; };

        // Longitud en el mundo para que el gizmo mida unos 100 px en pantalla
        const float length = depth * 200.0f / (size.y * projection[1][1]);
        const ImVec2 center = toScreen(origin);
        const ImVec2 mouse = ImGui::GetMousePos();

        constexpr int kSegments = 64;
        ImVec2 ring[3][kSegments + 1];
        ImVec2 axisEnd[3];
        ImVec2 quad[3][4];
        bool quadVisible[3] = { false, false, false };
        bool axisVisible[3] = { false, false, false };

        int hovered = -1;
        float nearest = 10.0f;
        float grabAngle = 0.0f;
        int grabAxis = 0;

        for (int i = 0; i < 3; ++i)
        {
            const int u = (i + 1) % 3, v = (i + 2) % 3;

            if (gTool == Tool::Rotate)
            {
                for (int s = 0; s <= kSegments; ++s)
                {
                    const float a = glm::two_pi<float>() * s / kSegments;
                    ring[i][s] = toScreen(origin + (unit(u) * std::cos(a) + unit(v) * std::sin(a)) * length);
                }
                for (int s = 0; s < kSegments; ++s)
                {
                    const float d = SegmentDistance(mouse, ring[i][s], ring[i][s + 1]);
                    if (d < nearest)
                    {
                        nearest = d;
                        hovered = i;
                        grabAxis = i;
                        grabAngle = glm::two_pi<float>() * (s + 0.5f) / kSegments;
                    }
                }
                continue;
            }

            axisEnd[i] = toScreen(origin + unit(i) * length);
            const float dx = axisEnd[i].x - center.x, dy = axisEnd[i].y - center.y;
            axisVisible[i] = dx * dx + dy * dy > 100.0f;   // no apunta a la camara
            if (axisVisible[i])
            {
                const ImVec2 from(center.x + dx * 0.15f, center.y + dy * 0.15f);
                const float d = SegmentDistance(mouse, from, axisEnd[i]);
                if (d < nearest) { nearest = d; hovered = i; }
            }
        }

        if (gTool == Tool::Move)
        {
            for (int i = 0; i < 3; ++i)
            {
                const glm::vec3 a = unit((i + 1) % 3) * length, b = unit((i + 2) % 3) * length;
                quad[i][0] = toScreen(origin + a * 0.25f + b * 0.25f);
                quad[i][1] = toScreen(origin + a * 0.50f + b * 0.25f);
                quad[i][2] = toScreen(origin + a * 0.50f + b * 0.50f);
                quad[i][3] = toScreen(origin + a * 0.25f + b * 0.50f);

                float area = 0.0f;
                for (int k = 0; k < 4; ++k)
                    area += quad[i][k].x * quad[i][(k + 1) % 4].y - quad[i][(k + 1) % 4].x * quad[i][k].y;
                quadVisible[i] = std::abs(area) * 0.5f > 80.0f;
                if (quadVisible[i] && InsideQuad(mouse, quad[i]))
                    hovered = 3 + i;
            }
        }
        if (gTool == Tool::Scale)
        {
            const float dx = mouse.x - center.x, dy = mouse.y - center.y;
            if (dx * dx + dy * dy < 100.0f)
                hovered = 6;
        }

        // ----- Empezar a arrastrar -----
        if (hovered >= 0 && ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        {
            gHeld = hovered;
            heldEntity = entity;
            startMouse = mouse;
            startLength = length;
            startValue = gTool == Tool::Move ? glm::vec3(transform->GetPosition())
                : gTool == Tool::Rotate ? glm::vec3(transform->GetRotation())
                : glm::vec3(transform->GetScale());

            if (gTool == Tool::Rotate)
            {
                // Tangente del anillo en el punto agarrado, en pixeles por radian
                const glm::vec3 a = unit((grabAxis + 1) % 3), b = unit((grabAxis + 2) % 3);
                auto at = [&](float angle)
                    { return toScreen(origin + (a * std::cos(angle) + b * std::sin(angle)) * length); };
                const ImVec2 p0 = at(grabAngle), p1 = at(grabAngle + 0.05f);
                startDirection = ImVec2((p1.x - p0.x) / 0.05f, (p1.y - p0.y) / 0.05f);
            }
            else if (hovered < 3)
                startDirection = ImVec2(axisEnd[hovered].x - center.x, axisEnd[hovered].y - center.y);
            else if (hovered < 6 && !HitPlane(viewProj, mouse, pos, size, origin, hovered - 3, startHit))
                gHeld = -1;
        }

        // ----- Arrastrar -----
        if (gHeld >= 0 && heldEntity == entity)
        {
            const float mx = mouse.x - startMouse.x, my = mouse.y - startMouse.y;
            const float len2 = std::max(startDirection.x * startDirection.x +
                startDirection.y * startDirection.y, 400.0f);
            const float amount = (mx * startDirection.x + my * startDirection.y) / len2;
            const bool snap = ImGui::GetIO().KeyCtrl;
            auto snapTo = [&](float x, float step) { return snap ? std::round(x / step) * step : x; };
            glm::vec3 value = startValue;

            if (gTool == Tool::Move && gHeld < 3)
            {
                value[gHeld] = snapTo(startValue[gHeld] + amount * startLength, 0.5f);
                transform->SetPosition(value);
            }
            else if (gTool == Tool::Move && gHeld < 6)
            {
                const int normal = gHeld - 3;
                glm::vec3 hit;
                if (HitPlane(viewProj, mouse, pos, size, startValue, normal, hit))
                {
                    for (int i = 0; i < 3; ++i)
                        if (i != normal)
                            value[i] = snapTo(startValue[i] + hit[i] - startHit[i], 0.5f);
                    transform->SetPosition(value);
                }
            }
            else if (gTool == Tool::Rotate && gHeld < 3)
            {
                value[gHeld] = snapTo(startValue[gHeld] + glm::degrees(amount), 15.0f);
                transform->SetRotation(value);
            }
            else if (gTool == Tool::Scale)
            {
                if (gHeld == 6)
                    value *= std::max(0.01f, snapTo(1.0f + (mx - my) / 100.0f, 0.1f));
                else
                    value[gHeld] = std::max(0.01f, snapTo(startValue[gHeld] * (1.0f + amount), 0.1f));
                transform->SetScale(value);
            }
        }

        // ----- Dibujo -----
        ImDrawList* draw = ImGui::GetWindowDrawList();
        const ImU32 colors[3] = { IM_COL32(230, 60, 70, 255),
                                  IM_COL32(90, 200, 60, 255),
                                  IM_COL32(60, 130, 240, 255) };
        const ImU32 yellow = IM_COL32(255, 220, 40, 255);
        const int active = gHeld >= 0 ? gHeld : hovered;
        draw->PushClipRect(pos, ImVec2(pos.x + size.x, pos.y + size.y), true);

        for (int i = 0; i < 3; ++i)
        {
            const ImU32 color = active == i ? yellow : colors[i];
            if (gTool == Tool::Rotate)
            {
                draw->AddPolyline(ring[i], kSegments + 1, color, ImDrawFlags_None, 3.0f);
                continue;
            }
            if (gTool == Tool::Move && quadVisible[i])
            {
                const ImU32 fill = active == 3 + i ? yellow : colors[i];
                draw->AddConvexPolyFilled(quad[i], 4, (fill & ~IM_COL32_A_MASK) | IM_COL32(0, 0, 0, 110));
                draw->AddPolyline(quad[i], 4, fill, ImDrawFlags_Closed, 1.5f);
            }
            if (!axisVisible[i])
                continue;
            draw->AddLine(center, axisEnd[i], color, 3.5f);
            if (gTool == Tool::Scale)
                draw->AddRectFilled(ImVec2(axisEnd[i].x - 6, axisEnd[i].y - 6),
                    ImVec2(axisEnd[i].x + 6, axisEnd[i].y + 6), color);
            else
            {
                // Punta de flecha
                float dx = axisEnd[i].x - center.x, dy = axisEnd[i].y - center.y;
                const float len = std::sqrt(dx * dx + dy * dy);
                dx /= len; dy /= len;
                draw->AddTriangleFilled(
                    ImVec2(axisEnd[i].x + dx * 12, axisEnd[i].y + dy * 12),
                    ImVec2(axisEnd[i].x - dy * 6, axisEnd[i].y + dx * 6),
                    ImVec2(axisEnd[i].x + dy * 6, axisEnd[i].y - dx * 6), color);
            }
        }
        draw->AddCircleFilled(center, gTool == Tool::Scale ? 7.0f : 4.0f,
            active == 6 ? yellow : IM_COL32_WHITE);
        draw->PopClipRect();

        return hovered >= 0 || gHeld >= 0;
    }

    // ---------- Seleccion con el raton ----------
    // Lanza un rayo desde el cursor contra la caja de cada entidad (la del
    // Collider si tiene; si no, un cubo de lado 1) y devuelve la mas cercana.
    size_t PickEntity(EditorContext& ctx, const ImVec2& pos, const ImVec2& size)
    {
        glm::vec4 nearPoint, farPoint;
        ScreenRay(ctx.scene.GetCamera().GetProjectionMatrix(size.x / size.y) *
            ctx.scene.GetCamera().GetViewMatrix(),
            ImGui::GetMousePos(), pos, size, nearPoint, farPoint);

        ECSManager& ecs = ctx.scene.GetECS();
        size_t best = INVALID_ENTITY;
        float bestT = std::numeric_limits<float>::max();

        for (auto& e : ctx.scene.GetObjects())
        {
            if (!e)
                continue;
            const size_t id = e->GetId();
            if (!ecs.HasComponent<TransformComponent>(id))
                continue;

            TransformComponent* transform = ecs.GetComponent<TransformComponent>(id);
            const glm::mat4 model = ModelMatrix(transform);

            glm::vec3 center(0.0f), half(0.5f);
            if (ecs.HasComponent<ColliderComponent>(id))
            {
                ColliderComponent* collider = ecs.GetComponent<ColliderComponent>(id);
                center = collider->offset;
                half = collider->size * 0.5f;
            }

            // El rayo en el espacio local de la entidad
            const glm::mat4 toLocal = glm::inverse(model);
            const glm::vec3 origin = glm::vec3(toLocal * nearPoint) - center;
            const glm::vec3 direction = glm::vec3(toLocal * (farPoint - nearPoint));

            const glm::vec3 t0 = (-half - origin) / direction;
            const glm::vec3 t1 = (half - origin) / direction;
            const glm::vec3 lo = glm::min(t0, t1);
            const glm::vec3 hi = glm::max(t0, t1);
            const float enter = std::max({ lo.x, lo.y, lo.z });
            const float exit = std::min({ hi.x, hi.y, hi.z });

            // enter > 0 descarta las cajas que contienen a la propia camara
            if (enter <= exit && enter > 0.0f && enter < bestT)
            {
                bestT = enter;
                best = id;
            }
        }
        return best;
    }

    // ---------- Content browser: rejilla de tarjetas ----------
    void AssetGrid(const std::vector<std::string>& items, const char* payload,
        const char* kind, const char* filter)
    {
        const float tile = 96.0f;
        const int columns = std::max(1, static_cast<int>(
            ImGui::GetContentRegionAvail().x / (tile + ImGui::GetStyle().ItemSpacing.x)));

        if (!ImGui::BeginTable("grid", columns))
            return;

        for (const auto& item : items)
        {
            if (!Matches(item, filter))
                continue;

            ImGui::TableNextColumn();
            ImGui::PushID(item.c_str());
            ImGui::Button(kind, ImVec2(tile, tile * 0.75f));

            if (ImGui::BeginDragDropSource())
            {
                ImGui::SetDragDropPayload(payload, item.c_str(), item.size() + 1);
                ImGui::TextUnformatted(item.c_str());
                ImGui::EndDragDropSource();
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", item.c_str());

            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + tile);
            ImGui::TextUnformatted(FileName(item).c_str());
            ImGui::PopTextWrapPos();
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
}
void DrawColliders(EditorContext& ctx, const ImVec2& pos, const ImVec2& size)
{
    if (!ctx.showColliders || size.y <= 0.0f)
        return;

    const glm::mat4 view = ctx.scene.GetCamera().GetViewMatrix();
    const glm::mat4 viewProj =
        ctx.scene.GetCamera().GetProjectionMatrix(size.x / size.y) * view;

    ECSManager& ecs = ctx.scene.GetECS();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->PushClipRect(pos, ImVec2(pos.x + size.x, pos.y + size.y), true);

    auto toScreen = [&](const glm::vec4& c)
        {
            return ImVec2(
                pos.x + (c.x / c.w * 0.5f + 0.5f) * size.x,
                pos.y + (0.5f - c.y / c.w * 0.5f) * size.y
            );
        };

    const glm::mat4 inverseView = glm::inverse(view);
    const glm::vec3 cameraRight = glm::normalize(glm::vec3(inverseView[0]));
    const glm::vec3 cameraUp = glm::normalize(glm::vec3(inverseView[1]));

    for (auto& e : ctx.scene.GetObjects())
    {
        if (!e)
            continue;

        const size_t id = e->GetId();

        if (!ecs.HasComponent<TransformComponent>(id) ||
            !ecs.HasComponent<ColliderComponent>(id))
            continue;

        TransformComponent* transform = ecs.GetComponent<TransformComponent>(id);
        ColliderComponent* collider = ecs.GetComponent<ColliderComponent>(id);

        const glm::mat4 model = ModelMatrix(transform);
        const glm::mat4 mvp = viewProj * model;
        const glm::vec3 center = collider->offset;

        const ImU32 color = collider->isTrigger
            ? IM_COL32(255, 210, 40, 255)
            : IM_COL32(60, 230, 110, 255);

        const float thickness = id == ctx.selected_entity ? 2.5f : 1.0f;

        if (collider->type == ColliderType::Sphere)
        {
            constexpr int segments = 64;
            const float radius = collider->radius;

            const glm::vec3 worldCenter =
                transform->GetPosition() + glm::mat3(model) * center;

            const glm::vec4 clipCenter =
                viewProj * glm::vec4(worldCenter, 1.0f);

            if (clipCenter.w > 0.01f)
            {
                ImVec2 previous;
                bool hasPrevious = false;

                for (int i = 0; i <= segments; ++i)
                {
                    const float angle =
                        glm::two_pi<float>() * static_cast<float>(i) / segments;

                    const glm::vec3 point = worldCenter +
                        radius * (cameraRight * std::cos(angle) +
                            cameraUp * std::sin(angle));

                    const glm::vec4 clip =
                        viewProj * glm::vec4(point, 1.0f);

                    if (clip.w <= 0.01f)
                    {
                        hasPrevious = false;
                        continue;
                    }

                    const ImVec2 current = toScreen(clip);

                    if (hasPrevious)
                        draw->AddLine(previous, current, color, thickness);

                    previous = current;
                    hasPrevious = true;
                }
            }
        }
        else if (collider->type == ColliderType::Box)
        {
            const glm::vec3 half = collider->halfExtent;
            glm::vec4 corner[8];

            for (int i = 0; i < 8; ++i)
            {
                const glm::vec3 sign(
                    (i & 1) ? 1.0f : -1.0f,
                    (i & 2) ? 1.0f : -1.0f,
                    (i & 4) ? 1.0f : -1.0f
                );

                corner[i] = mvp * glm::vec4(center + half * sign, 1.0f);
            }

            for (int i = 0; i < 8; ++i)
            {
                for (int bit = 1; bit < 8; bit <<= 1)
                {
                    if (i & bit)
                        continue;

                    glm::vec4 a = corner[i];
                    glm::vec4 b = corner[i | bit];

                    const float nearW = 0.01f;

                    if (a.w < nearW && b.w < nearW)
                        continue;

                    if (a.w < nearW)
                        a = glm::mix(a, b, (nearW - a.w) / (b.w - a.w));

                    if (b.w < nearW)
                        b = glm::mix(b, a, (nearW - b.w) / (a.w - b.w));

                    draw->AddLine(toScreen(a), toScreen(b), color, thickness);
                }
            }
        }
    }

    draw->PopClipRect();
}

void ViewportPanel::DrawPanel(EditorContext& editor_ctx)
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4, 4));
    ImGui::Begin("Viewport", nullptr,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();

    GizmoShortcuts();
    GizmoToolbar();

    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImVec2 size = ImGui::GetContentRegionAvail();

    const int width = static_cast<int>(size.x);
    const int height = static_cast<int>(size.y);

    if (width > 0 && height > 0)
    {
        Framebuffer& fbo = editor_ctx.framebuffer_o;
        if (fbo.GetHeight() != height || fbo.GetWidth() != width)
            fbo.Resize(width, height);

        ImGui::Image(static_cast<ImTextureID>(editor_ctx.viewport_framebuffer),
            size, ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));

        const bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);

        // Un único target que acepta los dos tipos
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENTITY_DRAG"))
            {
                if (payload->DataSize == sizeof(size_t))
                    editor_ctx.selected_entity = *static_cast<const size_t*>(payload->Data);
            }
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENTITY_TYPE"))
                editor_ctx.scene.CreateObject(std::string(static_cast<const char*>(payload->Data)));

            ImGui::EndDragDropTarget();
        }

        const bool onGizmo = DrawGizmo(editor_ctx, pos, size);

        DrawColliders(editor_ctx, pos, size);

        // Un clic en un objeto lo selecciona. Un clic en el vacio no hace nada,
        // para no perder la seleccion al fallar una flecha; Esc deselecciona.
        if (clicked && !onGizmo)
        {
            const size_t picked = PickEntity(editor_ctx, pos, size);
            if (picked != INVALID_ENTITY)
                editor_ctx.selected_entity = picked;
        }
        if (ImGui::IsWindowFocused() && ImGui::IsKeyPressed(ImGuiKey_Escape))
            editor_ctx.selected_entity = INVALID_ENTITY;

    }

    ImGui::End();
}

void HierarchyPanel::DrawPanel(EditorContext& editor_ctx)
{
    ImGui::Begin("Hierarchy");

    static char filter[128] = "";
    ImGui::SetNextItemWidth(-ImGui::GetFrameHeight() - ImGui::GetStyle().ItemSpacing.x);
    ImGui::InputTextWithHint("##search", "Buscar...", filter, sizeof(filter));
    ImGui::SameLine();
    if (ImGui::Button("+", ImVec2(ImGui::GetFrameHeight(), 0)))
        ImGui::OpenPopup("CreateEntity");

    std::optional<std::string> entityToCreate;
    if (ImGui::BeginPopup("CreateEntity"))
    {
        auto&& factory = editor_ctx.scene.GetEntityFactory();
        for (const auto& name : factory.GetNames())
            if (ImGui::MenuItem(name.c_str()))
                entityToCreate = name;
        ImGui::EndPopup();
    }
    ImGui::Separator();

    std::optional<size_t> entityToDelete;

    for (auto& e : editor_ctx.scene.GetObjects())
    {
        if (!e)
            continue;

        const size_t id = e->GetId();
        const std::string name = e->GetName();
        if (!Matches(name, filter))
            continue;

        ImGui::PushID(static_cast<int>(id));

        if (ImGui::Selectable(name.c_str(), editor_ctx.selected_entity == id))
            editor_ctx.selected_entity = id;

        if (ImGui::BeginDragDropSource())
        {
            ImGui::SetDragDropPayload("ENTITY_DRAG", &id, sizeof(size_t));
            ImGui::TextUnformatted(name.c_str());
            ImGui::EndDragDropSource();
        }

        if (ImGui::BeginPopupContextItem("EntityContextMenu"))
        {
            if (ImGui::MenuItem("Select")) editor_ctx.selected_entity = id;
            ImGui::Separator();
            if (ImGui::MenuItem("Delete")) entityToDelete = id;
            ImGui::EndPopup();
        }

        ImGui::PopID();
    }

    // Se modifica la escena fuera del bucle para no invalidar el iterador
    if (entityToCreate)
        editor_ctx.scene.CreateObject(*entityToCreate);

    if (entityToDelete)
    {
        editor_ctx.scene.RemoveEntity(*entityToDelete);
        if (editor_ctx.selected_entity == *entityToDelete)
            editor_ctx.selected_entity = INVALID_ENTITY;
    }

    ImGui::End();
}

void ComponentsPanel::DrawPanel(EditorContext& editor_ctx)
{
    ECSManager& ecs = editor_ctx.scene.GetECS();

    ImGui::Begin("Inspector");
    size_t entity = editor_ctx.selected_entity;
    if (entity == INVALID_ENTITY)
    {
        ImGui::Text("No entity selected");
        ImGui::End();
        return;
    }
    ImGui::TextDisabled("Entity %zu", entity);
    ImGui::Separator();
    if (ImGui::Button("+ Add Component", ImVec2(-FLT_MIN, 0)))
    {
        ImGui::OpenPopup("AddComponentPopup");
    }
    if (ImGui::BeginPopup("AddComponentPopup"))
    {
        if (!ecs.HasComponent<TransformComponent>(entity)) { if (ImGui::MenuItem("Transform")) { ecs.AddComponent<TransformComponent>(entity); } }
        if (!ecs.HasComponent<MaterialComponent>(entity)) { if (ImGui::MenuItem("Material")) { ecs.AddComponent<MaterialComponent>(entity); } }
        if (!ecs.HasComponent<MeshComponent>(entity)) { if (ImGui::MenuItem("Mesh")) { ecs.AddComponent<MeshComponent>(entity); } }
        if (!ecs.HasComponent<CameraComponent>(entity)) { if (ImGui::MenuItem("Camera")) { ecs.AddComponent<CameraComponent>(entity); } }
        if (!ecs.HasComponent<LightComponent>(entity)) { if (ImGui::MenuItem("Light")) { ecs.AddComponent<LightComponent>(entity); } }
        if (!ecs.HasComponent<RigidBodyComponent>(entity)) { if (ImGui::MenuItem("RigidBody")) { ecs.AddComponent<RigidBodyComponent>(entity); } }
        if (!ecs.HasComponent<ColliderComponent>(entity)) { if (ImGui::MenuItem("Collision")) { ecs.AddComponent<ColliderComponent>(entity); } }
        if (!ecs.HasComponent<ParticleComponent>(entity)) { if (ImGui::MenuItem("Particle")) { ecs.AddComponent<ParticleComponent>(entity); } }



        ImGui::EndPopup();
    }
    ImGui::Separator();
    if (ecs.HasComponent<TransformComponent>(entity))
    {
        if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen))
        {
            TransformComponent* transform = ecs.GetComponent<TransformComponent>(entity);
            glm::vec3 position = transform->GetPosition();
            glm::vec3 rotation = transform->GetRotation();
            glm::vec3 scale = transform->GetScale();
            if (BeginProperties("transform"))
            {
                if (Vec3Control("Position", position, 0.0f, 0.1f)) transform->SetPosition(position);
                if (Vec3Control("Rotation", rotation, 0.0f, 0.5f)) transform->SetRotation(rotation);
                if (Vec3Control("Scale", scale, 1.0f, 0.05f)) transform->SetScale(scale);
                ImGui::EndTable();
            }
        }
    }
    if (ecs.HasComponent<MaterialComponent>(entity))
    {
        if (ImGui::CollapsingHeader("Material", ImGuiTreeNodeFlags_DefaultOpen))
        {
            MaterialComponent* material = ecs.GetComponent<MaterialComponent>(entity);
            MaterialData& data = material->GetMaterial();
            if (BeginProperties("material"))
            {
                Property("Color");     ImGui::ColorEdit4("##color", &data.GetColor().x);
                Property("Roughness"); ImGui::SliderFloat("##rough", &data.GetRoughness(), 0.0f, 1.0f);
                Property("Metallic");  ImGui::SliderFloat("##metal", &data.GetMetallic(), 0.0f, 1.0f);
                Property("AO");        ImGui::SliderFloat("##ao", &data.GetAO(), 0.0f, 1.0f);
                ImGui::EndTable();
            }
        }
    }
    if (ecs.HasComponent<CameraComponent>(entity))
    {
        if (ImGui::CollapsingHeader("Camera"))
        {
            CameraComponent* camera = ecs.GetComponent<CameraComponent>(entity);
            if (BeginProperties("camera"))
            {
                Property("FOV");        ImGui::DragFloat("##fov", &camera->fov_, 0.1f, 1.0f, 179.0f);
                Property("Near Plane"); ImGui::DragFloat("##near", &camera->near_plane_, 0.01f, 0.001f, 100.0f);
                Property("Far Plane");  ImGui::DragFloat("##far", &camera->far_plane_, 1.0f, 1.0f, 10000.0f);
                ImGui::EndTable();
            }
        }
    }
    if (ecs.HasComponent<MeshComponent>(entity))
    {
        if (ImGui::CollapsingHeader("Mesh", ImGuiTreeNodeFlags_DefaultOpen))
        {
            MeshComponent* mesh = ecs.GetComponent<MeshComponent>(entity);
            AssetManager& asset_manager = editor_ctx.scene.GetAssetManager();

            // Ranura de modelo: suelta aquí un modelo del Content Browser
            const std::string label = mesh->IsValid() ? FileName(mesh->GetPath()) : "Arrastra un modelo aqui";
            ImGui::Button(label.c_str(), ImVec2(-FLT_MIN, 36.0f));

            if (ImGui::BeginDragDropTarget())
            {
                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("MODEL_TYPE")) {
                    const char* name = static_cast<const char*>(payload->Data);
                    mesh->SetModel(asset_manager.Get<Model>(name), name);
                }
                ImGui::EndDragDropTarget();
            }

            if (mesh->IsValid()) {
                int i = 0;
                for (const auto& submesh : *mesh->GetMeshes()) {
                    ImGui::PushID(i);
                    const std::string name = "SubMesh " + std::to_string(i);
                    ImGui::Selectable(name.c_str());
                    if (ImGui::BeginDragDropTarget())
                    {
                        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("TEXTURE")) {
                            const char* texture = static_cast<const char*>(payload->Data);
                            // TODO: asignar 'texture' al material de este submesh
                            (void)texture;
                        }
                        ImGui::EndDragDropTarget();
                    }
                    (void)submesh;
                    ImGui::PopID();
                    i++;
                }
            }
        }
    }


    if (ecs.HasComponent<LightComponent>(entity))
    {
        if (ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen))
        {
            LightComponent* light = ecs.GetComponent<LightComponent>(entity);
            if (BeginProperties("light"))
            {
                Property("Color"); ImGui::ColorEdit3("##color", &light->GetColor().x);
                Vec3Control("Direction", light->GetDirection(), 0.0f, 0.01f, -1.0f, 1.0f);

                Property("Type");
                const std::string name = light->GetTypeName();
                const std::vector<std::string> names = light->GetAllTypeNames();
                if (ImGui::BeginCombo("##type", name.c_str())) {
                    for (int i = 0; i < static_cast<int>(names.size()); i++) {
                        if (ImGui::Selectable(names[i].c_str(), names[i] == name))
                            light->SetType(i);
                    }
                    ImGui::EndCombo();
                }
                if (light->type_ != LightType::Point_Light) {
                    Property("Cast shadows"); ImGui::Checkbox("##cast_shadows", &light->cast_shadows);
                    if (light->cast_shadows) {
                        if (light->type_ == LightType::Directional_Light) {
                            Property("Shadow distance");
                            ImGui::DragFloat("##shadow_distance", &light->shadow_distance, 0.5f, 1.0f, 500.0f, "%.1f");
                        }
                        Property("Shadow softness");
                        ImGui::SliderFloat("##shadow_softness", &light->shadow_softness, 0.0f, 3.0f, "%.2f");
                        Property("Shadow bias");
                        ImGui::SliderFloat("##shadow_bias", &light->shadow_bias, 0.0f, 4.0f, "%.2f");
                    }
                }
                ImGui::EndTable();
            }
        }
    }

    if (ecs.HasComponent<RigidBodyComponent>(entity))
    {
        if (ImGui::CollapsingHeader("RigidBody", ImGuiTreeNodeFlags_DefaultOpen))
        {
            RigidBodyComponent* rb = ecs.GetComponent<RigidBodyComponent>(entity);

            const char* bodyTypes[] = { "Static", "Dynamic" };

            int currentType = static_cast<int>(rb->type);

            if (BeginProperties("rigidbody"))
            {
                Property("Body Type");
                if (ImGui::Combo("##body", &currentType, bodyTypes, IM_ARRAYSIZE(bodyTypes)))
                    rb->type = static_cast<BodyType>(currentType);
                Property("Use Gravity"); ImGui::Checkbox("##gravity", &rb->useGravity);
                Property("Mass");        ImGui::DragFloat("##mass", &rb->mass, 0.1f, 0.1f, 1000.0f);
                ImGui::EndTable();
            }
        }
    }

    if (ecs.HasComponent<ColliderComponent>(entity))
    {
        if (ImGui::CollapsingHeader("Collider", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ColliderComponent* collider = ecs.GetComponent<ColliderComponent>(entity);

            if (BeginProperties("collider"))
            {
                int type = static_cast<int>(collider->type);
                const char* types[] = { "Box", "Sphere" };

                Property("Shape");
                if (ImGui::Combo("##shape", &type, types, IM_ARRAYSIZE(types)))
                    collider->type = static_cast<ColliderType>(type);

                Property("Is Trigger");
                ImGui::Checkbox("##trigger", &collider->isTrigger);

                if (collider->type == ColliderType::Box)
                {
                    Vec3Control("Half Extent", collider->halfExtent, 0.5f, 0.05f, 0.01f, 100.0f);
                }
                else if (collider->type == ColliderType::Sphere)
                {
                    Property("Radius");
                    ImGui::DragFloat("##radius", &collider->radius, 0.05f, 0.01f, 100.0f, "%.2f");
                }

                Vec3Control("Offset", collider->offset, 0.0f, 0.05f);
                ImGui::EndTable();
            }
        }
    }

    if (ecs.HasComponent<ParticleComponent>(entity))
    {
        if (ImGui::CollapsingHeader("Particle", ImGuiTreeNodeFlags_DefaultOpen)) {

            ParticleComponent* particle = ecs.GetComponent<ParticleComponent>(entity);
            AssetManager& asset_manager = editor_ctx.scene.GetAssetManager();

            if (BeginProperties("particle"))
            {
               /* const std::string label = particle->IsValid() ? FileName(particle->GetPath()) : "Arrastra un modelo aqui";
                ImGui::Button(label.c_str(), ImVec2(-FLT_MIN, 36.0f));

                if (ImGui::BeginDragDropTarget())
                {
                    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("MODEL_TYPE")) {
                        const char* name = static_cast<const char*>(payload->Data);
                        particle->SetModel(asset_manager.Get<Model>(name));
                    }
                    ImGui::EndDragDropTarget();
                }*/

                Property("Amount");           ImGui::DragInt("##amount", &particle->amount_, 1, 100,100000);
                Property("Spawn Rate");       ImGui::DragFloat("##spawn rate", &particle->spawn_rate_,0.01f, 0.01f, 100.0f);
                Property("Live Time");        ImGui::DragFloat("##live time", &particle->live_time_, 0.01f, 0.01f, 100.0f);

                Vec3Control("Dirrection", particle->dirrection_, 0.0f, 0.05f, -1.0f, 1.0f);
                Property("Velocity Start");            ImGui::DragFloat("##selocity start", &particle->velocity_start_, 0.01f, 0.01f, 10000.0f);
                Property("Velocity End");            ImGui::DragFloat("##velocity end", &particle->velocity_end_, 0.01f, 0.01f, 10000.0f);

                Property("Size start");        ImGui::DragFloat("##size start", &particle->size_start_, 0.01f, 0.01f, 100.0f);
                Property("Size end");        ImGui::DragFloat("##size end", &particle->size_end_, 0.01f, 0.01f, 100.0f);

                Property("Color start"); ImGui::ColorEdit3("##color start", &particle->color_start_.x);
                Property("Color end"); ImGui::ColorEdit3("##color end", &particle->color_end_.x);



                ImGui::EndTable();
            }
        }
    }

    ImGui::End();
}

void ContentBrowserPanel::DrawPanel(EditorContext& editor_ctx)
{
    ImGui::Begin("Content Browser");

    static char filter[128] = "";
    ImGui::SetNextItemWidth(260.0f);
    ImGui::InputTextWithHint("##search", "Buscar assets...", filter, sizeof(filter));

    AssetManager& asset_manager = editor_ctx.scene.GetAssetManager();

    if (ImGui::BeginTabBar("AssetTabs"))
    {
        if (ImGui::BeginTabItem("Models"))
        {
            std::vector<std::string> paths;
            for (const auto& path : asset_manager.GetPathsModel()) paths.push_back(path);
            AssetGrid(paths, "MODEL_TYPE", "MODEL", filter);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Textures"))
        {
            std::vector<std::string> paths;
            for (const auto& path : asset_manager.GetPathsTextures()) paths.push_back(path);
            AssetGrid(paths, "TEXTURE", "TEX", filter);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Entities"))
        {
            auto&& factory = editor_ctx.scene.GetEntityFactory();
            std::vector<std::string> names;
            for (const auto& name : factory.GetNames()) names.push_back(name);
            AssetGrid(names, "ENTITY_TYPE", "ENTITY", filter);
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::End();
}

void ToolbarPanel::DrawPanel(EditorContext& ctx)
{
    ImGui::Begin("Toolbar", nullptr,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    const bool playing = ctx.state == EditorState::Playing;
    const bool paused = ctx.state == EditorState::Paused;

    // Play / Pause / Stop centrados
    const float buttonWidth = 80.0f;
    const float total = buttonWidth * 3 + ImGui::GetStyle().ItemSpacing.x * 2;
    const float start = (ImGui::GetWindowWidth() - total) * 0.5f;

    ImGui::Checkbox("Colliders", &ctx.showColliders);
    ImGui::SameLine();
    ImGui::Checkbox("Grid", &ctx.showGrid);
    ImGui::SameLine();
    ImGui::SetCursorPosX(std::max(start, ImGui::GetCursorPosX()));

    if (playing) ImGui::PushStyleColor(ImGuiCol_Button, kAccent);
    if (ImGui::Button(paused ? "Resume" : "Play", ImVec2(buttonWidth, 0)))
    {
        ctx.state = EditorState::Playing;
        ctx.scene.SetSceneState(SceneState::Playing);
    }
    if (playing) ImGui::PopStyleColor();

    ImGui::SameLine();
    ImGui::BeginDisabled(ctx.state == EditorState::Edit);
    if (ImGui::Button("Pause", ImVec2(buttonWidth, 0)))
    {
        ctx.state = EditorState::Paused;
        ctx.scene.SetSceneState(SceneState::Paused);
    }
    ImGui::SameLine();
    if (ImGui::Button("Stop", ImVec2(buttonWidth, 0)))
    {
        ctx.state = EditorState::Edit;
        ctx.scene.SetSceneState(SceneState::Edit);
    }
    ImGui::EndDisabled();

    ImGui::End();
}


