#include "esp.h"
#include "../globals.h"
#include "../offsets.h"
#include "../core/hooks.h"
#include <imgui.h>
#include <vector>
#include <mutex>
#include <cmath>

namespace ESP {
    // Structures
    struct Vector3 {
        float x, y, z;

        float Distance(const Vector3& other) const {
            float dx = x - other.x;
            float dy = y - other.y;
            float dz = z - other.z;
            return sqrtf(dx * dx + dy * dy + dz * dz);
        }
    };

    struct Matrix4x4 {
        float m[16];
    };

    struct EntityInfo {
        Vector3 pos;
        float distance;
        int type; // 0=collectible, 1=chest, 2=enemy, 3=npc
        const char* name;
    };

    // Function types from game
    using GetVirtualPosFn = void(__fastcall*)(void* outPos, void* entity);
    using GetPlayerEntityFn = void*(__fastcall*)(void* entityMgr);
    using GetMainCameraFn = void*(__fastcall*)();
    using GetMatrixFn = void(__fastcall*)(void* camera, Matrix4x4* outMatrix);

    // Local state (not shared)
    static uintptr_t g_base = 0;
    static std::vector<EntityInfo> g_entities;
    static std::mutex g_mutex;

    // Hook for GetPlayerEntity
    using GetPlayerEntityOrigFn = void*(__fastcall*)(void* entityMgr);
    static GetPlayerEntityOrigFn oGetPlayerEntity = nullptr;

    static void* __fastcall hkGetPlayerEntity(void* entityMgr) {
        Globals::capturedEntityMgr = entityMgr;
        void* result = oGetPlayerEntity(entityMgr);
        if (result) {
            Globals::capturedPlayerEntity = result;
        }
        return result;
    }

    // Get entity position
    static Vector3 GetEntityPos(void* entity) {
        Vector3 pos = { 0, 0, 0 };
        auto fn = reinterpret_cast<GetVirtualPosFn>(Globals::fnGetVirtualPos);
        if (fn && entity) {
            fn(&pos, entity);
        }
        return pos;
    }

    // Matrix multiplication helper
    static void MultiplyMatrix(const float* a, const float* b, float* result) {
        for (int row = 0; row < 4; row++) {
            for (int col = 0; col < 4; col++) {
                result[row * 4 + col] = 0;
                for (int k = 0; k < 4; k++) {
                    result[row * 4 + col] += a[row * 4 + k] * b[k * 4 + col];
                }
            }
        }
    }

    // World to screen using View*Projection matrix
    static bool WorldToScreen(const Vector3& world, ImVec2& screen) {
        auto getMainCamera = reinterpret_cast<GetMainCameraFn>(Globals::fnCameraGetMain);
        auto getViewMatrix = reinterpret_cast<GetMatrixFn>(Globals::fnGetViewMatrix);
        auto getProjMatrix = reinterpret_cast<GetMatrixFn>(Globals::fnGetProjMatrix);

        if (!getMainCamera || !getViewMatrix || !getProjMatrix) return false;

        void* camera = getMainCamera();
        if (!camera) return false;

        // Get matrices from camera
        Matrix4x4 viewMatrix, projMatrix, viewProj;
        getViewMatrix(camera, &viewMatrix);
        getProjMatrix(camera, &projMatrix);

        // Calculate ViewProj = View * Proj
        MultiplyMatrix(viewMatrix.m, projMatrix.m, viewProj.m);

        // Transform world position to clip space
        float clipX = viewProj.m[0] * world.x + viewProj.m[4] * world.y + viewProj.m[8] * world.z + viewProj.m[12];
        float clipY = viewProj.m[1] * world.x + viewProj.m[5] * world.y + viewProj.m[9] * world.z + viewProj.m[13];
        float clipW = viewProj.m[3] * world.x + viewProj.m[7] * world.y + viewProj.m[11] * world.z + viewProj.m[15];

        // Behind camera check
        if (clipW <= 0.0f) return false;

        // NDC (Normalized Device Coordinates)
        float ndcX = clipX / clipW;
        float ndcY = clipY / clipW;

        // Get screen size
        ImGuiIO& io = ImGui::GetIO();
        float screenWidth = io.DisplaySize.x;
        float screenHeight = io.DisplaySize.y;

        // Convert to screen coordinates
        // Unity coordinate system: origin bottom-left, but ImGui uses top-left
        screen.x = (ndcX + 1.0f) * 0.5f * screenWidth;
        screen.y = (1.0f - ndcY) * 0.5f * screenHeight;  // Flip Y for ImGui

        // Check bounds
        return screen.x >= 0 && screen.x <= screenWidth &&
               screen.y >= 0 && screen.y <= screenHeight;
    }

    // Scan entities from EntityMgr
    static void ScanEntities() {
        void* entityMgr = Globals::capturedEntityMgr;
        void* player = Globals::capturedPlayerEntity;
        if (!entityMgr || !player) return;

        std::vector<EntityInfo> newEntities;
        Vector3 playerPos = GetEntityPos(player);

        try {
            void* dictPtr = *reinterpret_cast<void**>(
                reinterpret_cast<uintptr_t>(entityMgr) + Offsets::EntityMgr::EntityDict
            );
            if (!dictPtr) return;

            int count = *reinterpret_cast<int*>(reinterpret_cast<uintptr_t>(dictPtr) + 0x20);
            if (count <= 0 || count > 1000) return;

            void* entriesPtr = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(dictPtr) + 0x18);
            if (!entriesPtr) return;

            uintptr_t arrayDataStart = reinterpret_cast<uintptr_t>(entriesPtr) + 0x20;

            for (int i = 0; i < count && i < 200; i++) {
                uintptr_t entryPtr = arrayDataStart + i * 24;

                int hashCode = *reinterpret_cast<int*>(entryPtr);
                if (hashCode < 0) continue;

                void* entity = *reinterpret_cast<void**>(entryPtr + 16);
                if (!entity || entity == player) continue;

                // Skip harvest (BaseId 20000000~30000000)
                if (Globals::skipHarvest.load()) {
                    int baseId = *reinterpret_cast<int*>(reinterpret_cast<uintptr_t>(entity) + 0xE0);
                    if (baseId >= 20000000 && baseId < 30000000) continue;
                }

                Vector3 pos = GetEntityPos(entity);
                float dist = playerPos.Distance(pos);

                if (dist > Globals::espMaxDistance.load()) continue;

                EntityInfo info;
                info.pos = pos;
                info.distance = dist;
                info.type = 0;
                info.name = "Entity";

                newEntities.push_back(info);
            }
        }
        catch (...) {}

        std::lock_guard<std::mutex> lock(g_mutex);
        g_entities = std::move(newEntities);
    }

    bool Initialize(uintptr_t gameAssemblyBase) {
        g_base = gameAssemblyBase;

        // Initialize shared function pointers (Globals)
        Globals::fnGetVirtualPos = reinterpret_cast<void*>(g_base + Offsets::GetVirtualPos);
        Globals::fnCameraGetMain = reinterpret_cast<void*>(g_base + Offsets::CameraGetMain);
        Globals::fnGetViewMatrix = reinterpret_cast<void*>(g_base + Offsets::GetViewMatrix);
        Globals::fnGetProjMatrix = reinterpret_cast<void*>(g_base + Offsets::GetProjMatrix);
        Globals::fnBeginInteraction = reinterpret_cast<void*>(g_base + Offsets::BeginInteraction);
        Globals::fnGetEntity = reinterpret_cast<void*>(g_base + Offsets::GetEntity);

        // Hook GetPlayerEntity to capture EntityMgr and Player
        bool success = HookManager::CreateHook(
            g_base + Offsets::GetPlayerEntity,
            reinterpret_cast<void*>(&hkGetPlayerEntity),
            reinterpret_cast<void**>(&oGetPlayerEntity)
        );

        if (success) {
            HookManager::EnableHook(g_base + Offsets::GetPlayerEntity);
        }

        return success;
    }

    void Shutdown() {
        if (g_base) {
            HookManager::RemoveHook(g_base + Offsets::GetPlayerEntity);
        }
    }

    void Update() {
        if (!Globals::espEnabled.load()) return;
        ScanEntities();
    }

    void Render() {
        ImDrawList* drawList = ImGui::GetBackgroundDrawList();
        if (!drawList) return;

        // Fishing auto-continue click position indicator (always render)
        if (Globals::showFishingClickPos.load()) {
            ImGuiIO& io = ImGui::GetIO();
            float clickX = io.DisplaySize.x * 0.84f;
            float clickY = io.DisplaySize.y * 0.89f;

            // Draw crosshair at click position
            ImU32 clickColor = IM_COL32(255, 255, 0, 255); // Yellow
            drawList->AddCircle(ImVec2(clickX, clickY), 15.0f, clickColor, 0, 3.0f);
            drawList->AddLine(ImVec2(clickX - 20, clickY), ImVec2(clickX + 20, clickY), clickColor, 2.0f);
            drawList->AddLine(ImVec2(clickX, clickY - 20), ImVec2(clickX, clickY + 20), clickColor, 2.0f);
            drawList->AddText(ImVec2(clickX + 20, clickY - 10), clickColor, "Auto Click (5s)");
        }

        if (!Globals::espEnabled.load()) return;

        Update();

        std::lock_guard<std::mutex> lock(g_mutex);

        for (const auto& entity : g_entities) {
            ImVec2 screenPos;
            if (!WorldToScreen(entity.pos, screenPos)) continue;

            // Color based on type
            ImU32 color;
            const char* label;
            switch (entity.type) {
                case 1:
                    color = IM_COL32(255, 215, 0, 255); // Gold - Chest
                    label = "Chest";
                    break;
                case 2:
                    color = IM_COL32(255, 0, 0, 255); // Red - Enemy
                    label = "Enemy";
                    break;
                case 3:
                    color = IM_COL32(0, 255, 0, 255); // Green - NPC
                    label = "NPC";
                    break;
                default:
                    color = IM_COL32(0, 255, 255, 255); // Cyan - Item
                    label = "Item";
                    break;
            }

            // Draw tracer line from screen center
            if (Globals::espTracer.load()) {
                ImGuiIO& io = ImGui::GetIO();
                ImVec2 tracerStart(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);
                drawList->AddLine(tracerStart, screenPos, color, 1.0f);
            }

            // Draw marker
            drawList->AddCircleFilled(screenPos, 5.0f, color);
            drawList->AddCircle(screenPos, 6.0f, IM_COL32(0, 0, 0, 255), 0, 2.0f);

            // Draw label
            char text[64];
            if (Globals::espShowDistance.load()) {
                snprintf(text, sizeof(text), "%s [%.0fm]", label, entity.distance);
            } else {
                snprintf(text, sizeof(text), "%s", label);
            }

            ImVec2 textPos(screenPos.x + 10, screenPos.y - 7);
            drawList->AddText(textPos, color, text);
        }

        // Info overlay
        ImVec2 infoPos(10, 50);
        char infoText[64];
        snprintf(infoText, sizeof(infoText), "ESP: %zu entities", g_entities.size());
        drawList->AddText(infoPos, IM_COL32(255, 255, 255, 200), infoText);
    }
}
