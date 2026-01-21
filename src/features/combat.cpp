#include "combat.h"
#include "../core/hooks.h"
#include "../offsets.h"
#include "../globals.h"

namespace Combat {
    // Function types
    using GetSkillSpeedFn = float(__fastcall*)(void* entity, int skillId, int stageType);
    using RushCanEnterFn = int(__fastcall*)(void* thisPtr, int fromState);
    using SyncUserBeHitInfoFn = void(__fastcall*)(void* thisPtr, void* hitInfos);

    // Original functions
    static GetSkillSpeedFn oGetSkillSpeed = nullptr;
    static RushCanEnterFn oRushCanEnter = nullptr;
    static SyncUserBeHitInfoFn oSyncUserBeHitInfo = nullptr;

    // Hooked functions
    static float __fastcall hkGetSkillSpeed(void* entity, int skillId, int stageType) {
        float result = oGetSkillSpeed(entity, skillId, stageType);

        // Basic attack (skillId 1200~1219)
        if (skillId >= 1200 && skillId < 1220) {
            return result * Globals::atkSpeedMultiplier.load();
        }

        // Skill attack (skillId 1241, 1246)
        if (skillId == 1241 || skillId == 1246) {
            return result * Globals::skillAtkMultiplier.load();
        }

        return result;
    }

    static int __fastcall hkRushCanEnter(void* thisPtr, int fromState) {
        if (Globals::infiniteDodge.load()) {
            int result = oRushCanEnter(thisPtr, fromState);
            // If not success, force success
            if (result != 0) return 0; // ESuccess = 0
            return result;
        }
        return oRushCanEnter(thisPtr, fromState);
    }

    static void __fastcall hkSyncUserBeHitInfo(void* thisPtr, void* hitInfos) {
        if (Globals::godMode.load()) {
            // Block damage sync - do nothing
            return;
        }
        oSyncUserBeHitInfo(thisPtr, hitInfos);
    }

    bool Initialize(uintptr_t base) {
        bool success = true;

        // Attack speed
        success &= HookManager::CreateHook(
            base + Offsets::GetSkillSpeed,
            reinterpret_cast<void*>(&hkGetSkillSpeed),
            reinterpret_cast<void**>(&oGetSkillSpeed)
        );

        // Infinite dodge
        success &= HookManager::CreateHook(
            base + Offsets::RushCanEnter,
            reinterpret_cast<void*>(&hkRushCanEnter),
            reinterpret_cast<void**>(&oRushCanEnter)
        );

        // God mode (block damage sync)
        success &= HookManager::CreateHook(
            base + Offsets::SyncUserBeHitInfo,
            reinterpret_cast<void*>(&hkSyncUserBeHitInfo),
            reinterpret_cast<void**>(&oSyncUserBeHitInfo)
        );

        return success;
    }

    void Shutdown() {
        uintptr_t base = Globals::gameAssemblyBase;
        if (base == 0) return;

        HookManager::RemoveHook(base + Offsets::GetSkillSpeed);
        HookManager::RemoveHook(base + Offsets::RushCanEnter);
        HookManager::RemoveHook(base + Offsets::SyncUserBeHitInfo);
    }
}
