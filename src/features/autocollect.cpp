#include "autocollect.h"
#include "../globals.h"
#include "../offsets.h"
#include "../core/hooks.h"
#include <cmath>
#include <cstring>
#include <unordered_set>
#include <chrono>

namespace AutoCollect {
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

    // Function types
    using GetVirtualPosFn = void(__fastcall*)(Vector3* outPos, void* entity);
    using BeginInteractionFn = void(__fastcall*)(void* interactionMgr, uint64_t uuid, int cfgId, int templateId);
    using CheckValidFn = int(__fastcall*)(void* checkObj);
    using BeginPlayerInteractionStageFn = void(__fastcall*)(void* interactionMgr, void* tmpl, bool checkShowTips);

    // Local state (not shared)
    static uintptr_t g_base = 0;
    static std::unordered_set<uint64_t> g_recentCollects;
    static std::chrono::steady_clock::time_point g_lastCleanup;

    // Original functions
    static CheckValidFn oCheckValid = nullptr;
    static BeginPlayerInteractionStageFn oBeginPlayerInteractionStage = nullptr;

    // Hook to capture InteractionMgr (this pointer)
    static void __fastcall hkBeginPlayerInteractionStage(void* interactionMgr, void* tmpl, bool checkShowTips) {
        // Capture InteractionMgr
        if (interactionMgr && !Globals::capturedInteractionMgr) {
            Globals::capturedInteractionMgr = interactionMgr;
        }
        // Call original
        oBeginPlayerInteractionStage(interactionMgr, tmpl, checkShowTips);
    }

    // Check if should skip this interaction (NpcEnt, SceneObjectEnt, Harvest)
    static bool ShouldSkip(void* checkObj) {
        if (!checkObj) return true;

        try {
            // InteractionCheck.Host
            void* host = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(checkObj) + Offsets::InteractionCheck::Host);
            if (!host) return true;

            // Read klass pointer
            void* klass = *reinterpret_cast<void**>(host);
            if (!klass) return true;

            // Read name pointer at klass + 0x10
            const char* name = *reinterpret_cast<const char**>(reinterpret_cast<uintptr_t>(klass) + 0x10);
            if (!name) return true;

            // Skip NpcEnt and SceneObjectEnt
            if (strcmp(name, "NpcEnt") == 0 || strcmp(name, "SceneObjectEnt") == 0) {
                return true;
            }

            // Skip harvest (BaseId 20000000~30000000)
            if (Globals::skipHarvest.load()) {
                int baseId = *reinterpret_cast<int*>(reinterpret_cast<uintptr_t>(host) + 0xE0);
                if (baseId >= 20000000 && baseId < 30000000) {
                    return true;
                }
            }
        }
        catch (...) {
            return true;
        }

        return false;
    }

    // Get template info from check object
    static bool GetTemplateInfo(void* checkObj, uint64_t& outUuid, int& outCfgId) {
        if (!checkObj) return false;

        try {
            // InteractionCheck.template_
            void* tmpl = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(checkObj) + Offsets::InteractionCheck::Template);
            if (!tmpl) return false;

            // InteractionTemplate.interactionCfgId_
            outCfgId = *reinterpret_cast<int*>(reinterpret_cast<uintptr_t>(tmpl) + Offsets::InteractionTemplate::CfgId);

            // InteractionTemplate.HostUuid
            outUuid = *reinterpret_cast<uint64_t*>(reinterpret_cast<uintptr_t>(tmpl) + Offsets::InteractionTemplate::HostUuid);

            return true;
        }
        catch (...) {}

        return false;
    }

    // Get host entity from check object
    static void* GetHostEntity(void* checkObj) {
        if (!checkObj) return nullptr;

        try {
            return *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(checkObj) + Offsets::InteractionCheck::Host);
        }
        catch (...) {}

        return nullptr;
    }

    // Calculate distance between player and entity
    static float GetDistanceToPlayer(void* entity) {
        void* player = Globals::capturedPlayerEntity;
        auto getVirtualPos = reinterpret_cast<GetVirtualPosFn>(Globals::fnGetVirtualPos);
        if (!player || !entity || !getVirtualPos) return 9999.0f;

        try {
            Vector3 playerPos, entityPos;
            getVirtualPos(&playerPos, player);
            getVirtualPos(&entityPos, entity);
            return playerPos.Distance(entityPos);
        }
        catch (...) {}

        return 9999.0f;
    }

    // Cleanup old entries from recent collects
    static void CleanupRecentCollects() {
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::seconds>(now - g_lastCleanup).count() > 5) {
            g_recentCollects.clear();
            g_lastCleanup = now;
        }
    }

    // Hooked CheckValid
    static int __fastcall hkCheckValid(void* checkObj) {
        int result = oCheckValid(checkObj);

        if (!Globals::autoCollectEnabled.load()) return result;

        // Bypass OutOfRange (6) for non-NPCs within distance
        if (result == 6) {  // OutOfRange
            if (!ShouldSkip(checkObj) && Globals::capturedPlayerEntity) {
                void* host = GetHostEntity(checkObj);
                if (host) {
                    float dist = GetDistanceToPlayer(host);
                    if (dist <= Globals::autoCollectDistance.load()) {
                        result = 0;  // Success
                    }
                }
            }
        }

        // Auto collect on Success
        void* interactionMgr = Globals::capturedInteractionMgr;
        auto beginInteraction = reinterpret_cast<BeginInteractionFn>(Globals::fnBeginInteraction);
        if (result == 0 && interactionMgr && beginInteraction) {
            if (!ShouldSkip(checkObj)) {
                uint64_t uuid;
                int cfgId;
                if (GetTemplateInfo(checkObj, uuid, cfgId)) {
                    CleanupRecentCollects();

                    // Check if recently collected
                    if (g_recentCollects.find(uuid) == g_recentCollects.end()) {
                        g_recentCollects.insert(uuid);

                        // Auto interact
                        beginInteraction(interactionMgr, uuid, cfgId, 0);
                    }
                }
            }
        }

        return result;
    }

    bool Initialize(uintptr_t gameAssemblyBase) {
        g_base = gameAssemblyBase;
        g_lastCleanup = std::chrono::steady_clock::now();

        // Note: Function pointers initialized by ESP::Initialize (Globals::fn*)

        // Hook CheckValid
        bool success = HookManager::CreateHook(
            g_base + Offsets::CheckValid,
            reinterpret_cast<void*>(&hkCheckValid),
            reinterpret_cast<void**>(&oCheckValid)
        );

        // Hook BeginPlayerInteractionStage to capture InteractionMgr
        success &= HookManager::CreateHook(
            g_base + Offsets::BeginPlayerInteractionStage,
            reinterpret_cast<void*>(&hkBeginPlayerInteractionStage),
            reinterpret_cast<void**>(&oBeginPlayerInteractionStage)
        );

        if (success) {
            HookManager::EnableHook(g_base + Offsets::CheckValid);
            HookManager::EnableHook(g_base + Offsets::BeginPlayerInteractionStage);
        }

        return success;
    }

    void Shutdown() {
        if (g_base) {
            HookManager::RemoveHook(g_base + Offsets::CheckValid);
            HookManager::RemoveHook(g_base + Offsets::BeginPlayerInteractionStage);
        }
        Globals::capturedInteractionMgr = nullptr;
        g_recentCollects.clear();
    }
}
