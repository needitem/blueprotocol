#pragma once
#include <atomic>
#include <cstdint>

namespace Globals {
    // ============================================================
    // Base Address
    // ============================================================
    inline uintptr_t gameAssemblyBase = 0;

    // ============================================================
    // Captured Game Pointers (set by hooks)
    // ============================================================
    // Set by: ESP::hkGetPlayerEntity
    inline void* capturedPlayerEntity = nullptr;
    inline void* capturedEntityMgr = nullptr;

    // Set by: AutoCollect::hkCaptureInteractionMgr
    inline void* capturedInteractionMgr = nullptr;

    // ============================================================
    // Shared Function Pointers (initialized once)
    // ============================================================
    // void GetVirtualPos(Vector3* out, void* entity)
    inline void* fnGetVirtualPos = nullptr;
    // void* Camera.get_main()
    inline void* fnCameraGetMain = nullptr;
    // void get_worldToCameraMatrix_Injected(void* cam, Matrix4x4* out)
    inline void* fnGetViewMatrix = nullptr;
    // void get_projectionMatrix_Injected(void* cam, Matrix4x4* out)
    inline void* fnGetProjMatrix = nullptr;
    // void BeginInteraction(void* mgr, uint64 uuid, int cfgId, int templateId)
    inline void* fnBeginInteraction = nullptr;
    // void* GetEntity(void* entityMgr, int64 uuid)
    inline void* fnGetEntity = nullptr;

    // ============================================================
    // Feature Settings
    // ============================================================

    // Movement
    inline std::atomic<float> speedMultiplier{ 1.0f };
    inline std::atomic<float> jumpMultiplier{ 1.0f };

    // Combat
    inline std::atomic<float> atkSpeedMultiplier{ 1.0f };
    inline std::atomic<float> skillAtkMultiplier{ 1.0f };
    inline std::atomic<bool> infiniteDodge{ false };
    inline std::atomic<bool> godMode{ false };  // Block SyncUserBeHitInfo

    // Stamina
    inline std::atomic<bool> infiniteStamina{ false };

    // Skills
    inline std::atomic<bool> skillGaugeBypass{ false };

    // Hitbox
    inline std::atomic<bool> hitRangeEnabled{ false };      // Player hitbox expansion
    inline std::atomic<float> hitRangeMultiplier{ 5.0f };
    inline std::atomic<bool> enemyHitEnabled{ false };      // Enemy hitbox reduction
    inline std::atomic<float> enemyHitMultiplier{ 0.1f };

    // ESP
    inline std::atomic<bool> espEnabled{ false };
    inline std::atomic<bool> espChest{ true };
    inline std::atomic<bool> espCollectibles{ true };
    inline std::atomic<bool> espEnemies{ false };
    inline std::atomic<bool> espNPC{ false };
    inline std::atomic<float> espMaxDistance{ 200.0f };
    inline std::atomic<bool> espShowDistance{ true };
    inline std::atomic<bool> espTracer{ false };

    // Auto Collect
    inline std::atomic<bool> autoCollectEnabled{ false };
    inline std::atomic<float> autoCollectDistance{ 9.0f };
    inline std::atomic<bool> skipHarvest{ true };  // skip harvest items (BaseId 20000000~)

    // Auto Fishing
    inline std::atomic<bool> autoFishingEnabled{ false };
    inline std::atomic<bool> fastBite{ true };          // reduce wait time to 100ms
    inline std::atomic<bool> autoHarvest{ true };       // auto click on WaitHarvesting
    inline std::atomic<bool> autoQTE{ true };           // freeze fish + auto input
    inline std::atomic<bool> autoContinue{ true };      // auto click "continue fishing" button
    inline std::atomic<bool> autoReplaceRod{ true };    // auto replace broken rod
    inline std::atomic<int> fishCaught{ 0 };

    // Captured fishing pointers
    inline void* capturedFloatSystem = nullptr;

    // Fishing click indicator (screen position)
    inline std::atomic<bool> showFishingClickPos{ false };

    // Control
    inline std::atomic<bool> running{ true };
}
