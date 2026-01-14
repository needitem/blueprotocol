#include "stamina.h"
#include "../core/hooks.h"
#include "../offsets.h"
#include "../globals.h"

namespace Stamina {
    // Function types
    using ConsumeEnergyFn = void(__fastcall*)(void* thisPtr, int ability, int jumpType, int step);
    using GetContinuedChangeValFn = float(__fastcall*)(void* thisPtr);

    // Original functions
    static ConsumeEnergyFn oConsumeEnergy = nullptr;
    static GetContinuedChangeValFn oGetContinuedChangeVal = nullptr;

    // Hooked functions
    static void __fastcall hkConsumeEnergy(void* thisPtr, int ability, int jumpType, int step) {
        if (Globals::infiniteStamina.load()) {
            return; // Do nothing - no stamina consumption
        }
        oConsumeEnergy(thisPtr, ability, jumpType, step);
    }

    static float __fastcall hkGetContinuedChangeVal(void* thisPtr) {
        if (Globals::infiniteStamina.load()) {
            return 0.0f; // No continuous consumption
        }
        return oGetContinuedChangeVal(thisPtr);
    }

    bool Initialize(uintptr_t base) {
        bool success = true;

        // Instant consumption
        success &= HookManager::CreateHook(
            base + Offsets::ConsumeEnergy,
            reinterpret_cast<void*>(&hkConsumeEnergy),
            reinterpret_cast<void**>(&oConsumeEnergy)
        );

        // Continuous consumption
        success &= HookManager::CreateHook(
            base + Offsets::GetContinuedChangeVal,
            reinterpret_cast<void*>(&hkGetContinuedChangeVal),
            reinterpret_cast<void**>(&oGetContinuedChangeVal)
        );

        return success;
    }

    void Shutdown() {
        uintptr_t base = Globals::gameAssemblyBase;
        if (base == 0) return;

        HookManager::RemoveHook(base + Offsets::ConsumeEnergy);
        HookManager::RemoveHook(base + Offsets::GetContinuedChangeVal);
    }
}
