#include "movement.h"
#include "../core/hooks.h"
#include "../offsets.h"
#include "../globals.h"

namespace Movement {
    // Function types
    using GetSpeedFn = float(__fastcall*)(void* entity);
    using GetVerVelocityFn = float(__fastcall*)(void* thisPtr, int jumpStep);

    // Original functions
    static GetSpeedFn oGetWalkSpeed = nullptr;
    static GetSpeedFn oGetRunSpeed = nullptr;
    static GetSpeedFn oGetDashSpeed = nullptr;
    static GetVerVelocityFn oGetVerVelocity = nullptr;

    // Hooked functions
    static float __fastcall hkGetWalkSpeed(void* entity) {
        return oGetWalkSpeed(entity) * Globals::speedMultiplier.load();
    }

    static float __fastcall hkGetRunSpeed(void* entity) {
        return oGetRunSpeed(entity) * Globals::speedMultiplier.load();
    }

    static float __fastcall hkGetDashSpeed(void* entity) {
        return oGetDashSpeed(entity) * Globals::speedMultiplier.load();
    }

    static float __fastcall hkGetVerVelocity(void* thisPtr, int jumpStep) {
        return oGetVerVelocity(thisPtr, jumpStep) * Globals::jumpMultiplier.load();
    }

    bool Initialize(uintptr_t base) {
        bool success = true;

        // Walk speed
        success &= HookManager::CreateHook(
            base + Offsets::GetWalkSpeed,
            reinterpret_cast<void*>(&hkGetWalkSpeed),
            reinterpret_cast<void**>(&oGetWalkSpeed)
        );

        // Run speed
        success &= HookManager::CreateHook(
            base + Offsets::GetRunSpeed,
            reinterpret_cast<void*>(&hkGetRunSpeed),
            reinterpret_cast<void**>(&oGetRunSpeed)
        );

        // Dash speed
        success &= HookManager::CreateHook(
            base + Offsets::GetDashSpeed,
            reinterpret_cast<void*>(&hkGetDashSpeed),
            reinterpret_cast<void**>(&oGetDashSpeed)
        );

        // Jump velocity
        success &= HookManager::CreateHook(
            base + Offsets::GetVerVelocity,
            reinterpret_cast<void*>(&hkGetVerVelocity),
            reinterpret_cast<void**>(&oGetVerVelocity)
        );

        return success;
    }

    void Shutdown() {
        uintptr_t base = Globals::gameAssemblyBase;
        if (base == 0) return;

        HookManager::RemoveHook(base + Offsets::GetWalkSpeed);
        HookManager::RemoveHook(base + Offsets::GetRunSpeed);
        HookManager::RemoveHook(base + Offsets::GetDashSpeed);
        HookManager::RemoveHook(base + Offsets::GetVerVelocity);
    }
}
