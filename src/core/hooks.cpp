#include "hooks.h"
#include <MinHook.h>

namespace HookManager {
    static bool s_initialized = false;

    bool Initialize() {
        if (s_initialized) return true;

        if (MH_Initialize() != MH_OK) {
            return false;
        }

        s_initialized = true;
        return true;
    }

    void Shutdown() {
        if (!s_initialized) return;

        MH_DisableHook(MH_ALL_HOOKS);
        MH_Uninitialize();
        s_initialized = false;
    }

    bool CreateHook(uintptr_t target, void* detour, void** original) {
        return MH_CreateHook(
            reinterpret_cast<LPVOID>(target),
            detour,
            original
        ) == MH_OK;
    }

    bool EnableHook(uintptr_t target) {
        return MH_EnableHook(reinterpret_cast<LPVOID>(target)) == MH_OK;
    }

    bool DisableHook(uintptr_t target) {
        return MH_DisableHook(reinterpret_cast<LPVOID>(target)) == MH_OK;
    }

    bool EnableAll() {
        return MH_EnableHook(MH_ALL_HOOKS) == MH_OK;
    }

    bool DisableAll() {
        return MH_DisableHook(MH_ALL_HOOKS) == MH_OK;
    }

    bool RemoveHook(uintptr_t target) {
        return MH_RemoveHook(reinterpret_cast<LPVOID>(target)) == MH_OK;
    }
}
