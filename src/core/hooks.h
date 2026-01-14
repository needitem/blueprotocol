#pragma once
#include <Windows.h>
#include <cstdint>

namespace HookManager {
    bool Initialize();
    void Shutdown();

    bool CreateHook(uintptr_t target, void* detour, void** original);
    bool EnableHook(uintptr_t target);
    bool DisableHook(uintptr_t target);
    bool EnableAll();
    bool DisableAll();
    bool RemoveHook(uintptr_t target);
}
