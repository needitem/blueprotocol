#include <Windows.h>
#include "globals.h"
#include "core/hooks.h"
#include "features/movement.h"
#include "features/combat.h"
#include "features/stamina.h"
#include "features/skills.h"
#include "features/hitbox.h"
#include "features/autocollect.h"
#include "features/autofishing.h"
#include "gui/hotkeys.h"
#include "gui/dx11_hook.h"
#include "gui/menu.h"
#include "gui/esp.h"

static HMODULE g_hModule = nullptr;
static bool g_guiInitialized = false;

void RenderCallback() {
    if (!g_guiInitialized) {
        if (DX11Hook::GetDevice() && DX11Hook::GetContext()) {
            g_guiInitialized = Menu::Initialize(DX11Hook::GetDevice(), DX11Hook::GetContext());
        }
    }

    if (g_guiInitialized) {
        Menu::Render();
    }
}

bool InitializeHooks() {
    // Wait for GameAssembly.dll to load
    HMODULE hGameAssembly = nullptr;
    for (int i = 0; i < 100; i++) {
        hGameAssembly = GetModuleHandleA("GameAssembly.dll");
        if (hGameAssembly) break;
        Sleep(100);
    }

    if (!hGameAssembly) {
        MessageBoxA(nullptr, "GameAssembly.dll not found!", "StarASIA", MB_OK | MB_ICONERROR);
        return false;
    }

    Globals::gameAssemblyBase = reinterpret_cast<uintptr_t>(hGameAssembly);

    // Initialize MinHook
    if (!HookManager::Initialize()) {
        MessageBoxA(nullptr, "Failed to initialize MinHook!", "StarASIA", MB_OK | MB_ICONERROR);
        return false;
    }

    // Initialize ESP first (sets up shared function pointers in Globals)
    ESP::Initialize(Globals::gameAssemblyBase);

    // Initialize all features
    bool success = true;
    success &= Movement::Initialize(Globals::gameAssemblyBase);
    success &= Combat::Initialize(Globals::gameAssemblyBase);
    success &= Stamina::Initialize(Globals::gameAssemblyBase);
    success &= Skills::Initialize(Globals::gameAssemblyBase);
    success &= Hitbox::Initialize(Globals::gameAssemblyBase);
    success &= AutoCollect::Initialize(Globals::gameAssemblyBase);
    success &= AutoFishing::Initialize(Globals::gameAssemblyBase);

    // Initialize DirectX hook for ImGui
    if (DX11Hook::Initialize()) {
        DX11Hook::SetRenderCallback(RenderCallback);
    }

    if (!success) {
        MessageBoxA(nullptr, "Failed to create some hooks!", "StarASIA", MB_OK | MB_ICONWARNING);
    }

    // Enable all hooks
    if (!HookManager::EnableAll()) {
        MessageBoxA(nullptr, "Failed to enable hooks!", "StarASIA", MB_OK | MB_ICONERROR);
        return false;
    }

    return true;
}

void Cleanup() {
    // Cleanup GUI
    Menu::Shutdown();
    DX11Hook::Shutdown();
    ESP::Shutdown();

    // Disable and remove hooks
    Movement::Shutdown();
    Combat::Shutdown();
    Stamina::Shutdown();
    Skills::Shutdown();
    Hitbox::Shutdown();
    AutoCollect::Shutdown();
    AutoFishing::Shutdown();

    HookManager::Shutdown();
}

DWORD WINAPI MainThread(LPVOID lpParam) {
    // Wait for game to fully load
    Sleep(5000);

    if (!InitializeHooks()) {
        FreeLibraryAndExitThread(g_hModule, 1);
        return 1;
    }

    // Main loop
    while (Globals::running.load()) {
        Hotkeys::ProcessInput();
        Sleep(10);
    }

    // Cleanup and unload
    Cleanup();
    Sleep(100);
    FreeLibraryAndExitThread(g_hModule, 0);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH:
        g_hModule = hModule;
        DisableThreadLibraryCalls(hModule);
        CreateThread(nullptr, 0, MainThread, nullptr, 0, nullptr);
        break;

    case DLL_PROCESS_DETACH:
        Globals::running.store(false);
        break;
    }
    return TRUE;
}
