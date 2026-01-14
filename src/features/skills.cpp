#include "skills.h"
#include "../core/hooks.h"
#include "../offsets.h"
#include "../globals.h"

namespace Skills {
    // Function types
    using GetBattleResByKeyFn = int(__fastcall*)(void* thisPtr, int key);

    // Original functions
    static GetBattleResByKeyFn oGetBattleResByKey = nullptr;

    // Hooked functions
    static int __fastcall hkGetBattleResByKey(void* thisPtr, int key) {
        if (Globals::skillGaugeBypass.load()) {
            return 9999; // Always have max gauge
        }
        return oGetBattleResByKey(thisPtr, key);
    }

    bool Initialize(uintptr_t base) {
        bool success = true;

        // Skill gauge bypass
        success &= HookManager::CreateHook(
            base + Offsets::GetBattleResByKey,
            reinterpret_cast<void*>(&hkGetBattleResByKey),
            reinterpret_cast<void**>(&oGetBattleResByKey)
        );

        return success;
    }

    void Shutdown() {
        uintptr_t base = Globals::gameAssemblyBase;
        if (base == 0) return;

        HookManager::RemoveHook(base + Offsets::GetBattleResByKey);
    }
}
