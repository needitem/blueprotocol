#include "autofishing.h"
#include "../core/hooks.h"
#include "../offsets.h"
#include "../globals.h"
#include <Windows.h>
#include <thread>

namespace AutoFishing {
    // Function types
    using CastingFishingRodFn = void(__fastcall*)(void* thisPtr, int fishId, int waitMills, float fishSpeed, float fishPathInterval, float biteTime, float fishStayInterval);
    using ChangeFishingStageFn = void(__fastcall*)(void* thisPtr, int stage);
    using GetFishingInputPressedFn = bool(__fastcall*)(void* thisPtr);
    using UpdateFishMoveFn = void(__fastcall*)(void* thisPtr, float deltaTime);
    using OnFishingStageChangeFn = void(__fastcall*)(void* thisPtr, int stage);
    using FishingSuccessFn = void(__fastcall*)(void* thisPtr, int fishSize);

    // Original functions
    static CastingFishingRodFn oCastingFishingRod = nullptr;
    static ChangeFishingStageFn oChangeFishingStage = nullptr;
    static GetFishingInputPressedFn oGetFishingInputPressed = nullptr;
    static UpdateFishMoveFn oUpdateFishMove = nullptr;
    static OnFishingStageChangeFn oOnFishingStageChange = nullptr;
    static FishingSuccessFn oFishingSuccess = nullptr;

    // State
    static bool s_inQTE = false;
    static bool s_mouseHeld = false;
    static int s_currentStage = -1;
    static bool s_waitingForReady = false;   // Waiting for WaitRod -> Ready transition (rod check)
    static bool s_waitingForCast = false;    // Waiting for Ready -> Casting transition (bait check)

    // Helper to hold/release mouse button
    static void HoldMouse(bool down) {
        INPUT input = { 0 };
        input.type = INPUT_MOUSE;
        input.mi.dwFlags = down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
        SendInput(1, &input, sizeof(INPUT));
        s_mouseHeld = down;
    }

    // Helper to freeze fish position
    static void FreezeFish() {
        if (Globals::capturedFloatSystem) {
            auto floatSys = reinterpret_cast<uint8_t*>(Globals::capturedFloatSystem);
            // fishMoving_ = false
            *reinterpret_cast<uint8_t*>(floatSys + Offsets::FloatSystem::FishMoving) = 0;
            // fishMoveType_ = 0
            *reinterpret_cast<int32_t*>(floatSys + Offsets::FloatSystem::FishMoveType) = 0;
        }
    }

    // Helper to simulate mouse click
    static void ClickMouse() {
        INPUT input = { 0 };
        input.type = INPUT_MOUSE;
        input.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
        SendInput(1, &input, sizeof(INPUT));

        input.mi.dwFlags = MOUSEEVENTF_LEFTUP;
        SendInput(1, &input, sizeof(INPUT));
    }

    // Helper to click at game window position (percentage based)
    static void ClickAtPosition(float xPercent, float yPercent) {
        // Find game window
        HWND hwnd = FindWindowA(nullptr, "StarASIA");
        if (!hwnd) {
            hwnd = GetForegroundWindow();  // Fallback to foreground window
        }

        // Get window client area
        RECT clientRect;
        GetClientRect(hwnd, &clientRect);
        int windowWidth = clientRect.right - clientRect.left;
        int windowHeight = clientRect.bottom - clientRect.top;

        // Calculate position within window
        int localX = static_cast<int>(windowWidth * xPercent);
        int localY = static_cast<int>(windowHeight * yPercent);

        // Convert to screen coordinates
        POINT screenPos = { localX, localY };
        ClientToScreen(hwnd, &screenPos);

        // Convert to absolute coordinates (0-65535 range)
        int screenWidth = GetSystemMetrics(SM_CXSCREEN);
        int screenHeight = GetSystemMetrics(SM_CYSCREEN);
        int absX = static_cast<int>((screenPos.x * 65535.0f) / screenWidth);
        int absY = static_cast<int>((screenPos.y * 65535.0f) / screenHeight);

        INPUT input = { 0 };
        input.type = INPUT_MOUSE;
        input.mi.dx = absX;
        input.mi.dy = absY;
        input.mi.dwFlags = MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_MOVE;
        SendInput(1, &input, sizeof(INPUT));

        Sleep(50);

        input.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
        SendInput(1, &input, sizeof(INPUT));

        input.mi.dwFlags = MOUSEEVENTF_LEFTUP;
        SendInput(1, &input, sizeof(INPUT));
    }

    // Helper to press a key
    static void PressKey(WORD vkCode) {
        INPUT input = { 0 };
        input.type = INPUT_KEYBOARD;
        input.ki.wVk = vkCode;
        input.ki.dwFlags = 0;
        SendInput(1, &input, sizeof(INPUT));
        Sleep(50);
        input.ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(1, &input, sizeof(INPUT));
    }

    // Replace broken rod: M -> click use button
    static void ReplaceRod() {
        PressKey('M');
        Sleep(1000);
        // Click "use" button at (1650, 580) for 1920x1080 = (0.86, 0.54)
        ClickAtPosition(0.86f, 0.54f);
        Sleep(500);
    }

    // Replace bait: N -> click use button (10% left of rod position)
    static void ReplaceBait() {
        PressKey('N');
        Sleep(1000);
        // Click "use" button at ~0.76, 0.54 (10% left of rod)
        ClickAtPosition(0.76f, 0.54f);
        Sleep(500);
    }

    // Hooked functions
    static void __fastcall hkCastingFishingRod(void* thisPtr, int fishId, int waitMills, float fishSpeed, float fishPathInterval, float biteTime, float fishStayInterval) {
        if (Globals::autoFishingEnabled.load() && Globals::fastBite.load()) {
            waitMills = 100; // Fast bite - reduce wait to 100ms
        }
        oCastingFishingRod(thisPtr, fishId, waitMills, fishSpeed, fishPathInterval, biteTime, fishStayInterval);
    }

    static void __fastcall hkChangeFishingStage(void* thisPtr, int stage) {
        int prevStage = s_currentStage;
        s_currentStage = stage;

        if (Globals::autoFishingEnabled.load()) {
            // Auto harvest click on WaitHarvesting
            if (Globals::autoHarvest.load() && stage == Offsets::FishingStage::WaitHarvesting) {
                Sleep(100);
                ClickMouse();
            }

            // QTE stages - freeze fish + hold mouse
            if (Globals::autoQTE.load()) {
                if (stage == Offsets::FishingStage::Hit ||
                    stage == Offsets::FishingStage::Control ||
                    stage == Offsets::FishingStage::PullUp) {
                    if (!s_inQTE) {
                        s_inQTE = true;
                        HoldMouse(true);
                        FreezeFish();
                    }
                } else {
                    if (s_inQTE) {
                        s_inQTE = false;
                        if (s_mouseHeld) {
                            HoldMouse(false);
                        }
                    }
                }
            }

            // Auto continue - click "Continue Fishing" button
            if (Globals::autoContinue.load() && stage == Offsets::FishingStage::FinishShowLoop) {
                std::thread([]() {
                    Globals::showFishingClickPos.store(true);
                    Sleep(4000);
                    ClickAtPosition(0.84f, 0.89f);
                    Globals::showFishingClickPos.store(false);
                }).detach();
            }

            // Auto cast - click to start fishing when ready
            if (Globals::autoContinue.load() && stage == Offsets::FishingStage::Ready) {
                s_waitingForReady = false;  // We reached Ready, no rod replacement needed
                s_waitingForCast = true;    // Start waiting for Ready -> Casting
                std::thread([]() {
                    Sleep(500);
                    ClickMouse();

                    // Check if we're stuck in Ready (no bait)
                    if (Globals::autoReplaceRod.load()) {
                        Sleep(1000);  // Wait 1 second for Ready -> Casting
                        if (s_currentStage == Offsets::FishingStage::Ready && s_waitingForCast) {
                            // Still in Ready after clicking = no bait
                            ReplaceBait();
                            Sleep(500);
                            ClickMouse();  // Try casting again
                        }
                    }
                    s_waitingForCast = false;
                }).detach();
            }

            // Detect broken rod: stuck in WaitRod (never reaches Ready)
            if (Globals::autoReplaceRod.load() && stage == Offsets::FishingStage::WaitRod) {
                if (!s_waitingForReady) {
                    s_waitingForReady = true;
                    std::thread([]() {
                        Sleep(1000);  // Wait 1 second for WaitRod -> Ready transition
                        if (s_currentStage == Offsets::FishingStage::WaitRod && s_waitingForReady) {
                            // Still in WaitRod = rod broken, replace it
                            ReplaceRod();
                            s_waitingForReady = false;
                        }
                    }).detach();
                }
            }

            // Clear waiting flags when stage changes
            if (stage != Offsets::FishingStage::WaitRod) {
                s_waitingForReady = false;
            }
            if (stage != Offsets::FishingStage::Ready) {
                s_waitingForCast = false;
            }
        }

        oChangeFishingStage(thisPtr, stage);
    }

    static bool __fastcall hkGetFishingInputPressed(void* thisPtr) {
        if (Globals::autoFishingEnabled.load() && Globals::autoQTE.load() && s_inQTE) {
            return true; // Always pressing during QTE
        }
        return oGetFishingInputPressed(thisPtr);
    }

    static void __fastcall hkUpdateFishMove(void* thisPtr, float deltaTime) {
        Globals::capturedFloatSystem = thisPtr;

        if (Globals::autoFishingEnabled.load() && Globals::autoQTE.load() && s_inQTE) {
            FreezeFish();
            return; // Skip movement update
        }
        oUpdateFishMove(thisPtr, deltaTime);
    }

    static void __fastcall hkOnFishingStageChange(void* thisPtr, int stage) {
        Globals::capturedFloatSystem = thisPtr;
        oOnFishingStageChange(thisPtr, stage);
    }

    static void __fastcall hkFishingSuccess(void* thisPtr, int fishSize) {
        Globals::fishCaught.fetch_add(1);
        oFishingSuccess(thisPtr, fishSize);
    }

    bool Initialize(uintptr_t base) {
        bool success = true;

        success &= HookManager::CreateHook(
            base + Offsets::CastingFishingRod,
            reinterpret_cast<void*>(&hkCastingFishingRod),
            reinterpret_cast<void**>(&oCastingFishingRod)
        );

        success &= HookManager::CreateHook(
            base + Offsets::ChangeFishingStage,
            reinterpret_cast<void*>(&hkChangeFishingStage),
            reinterpret_cast<void**>(&oChangeFishingStage)
        );

        success &= HookManager::CreateHook(
            base + Offsets::GetFishingInputPressed,
            reinterpret_cast<void*>(&hkGetFishingInputPressed),
            reinterpret_cast<void**>(&oGetFishingInputPressed)
        );

        success &= HookManager::CreateHook(
            base + Offsets::UpdateFishMove,
            reinterpret_cast<void*>(&hkUpdateFishMove),
            reinterpret_cast<void**>(&oUpdateFishMove)
        );

        success &= HookManager::CreateHook(
            base + Offsets::OnFishingStageChange,
            reinterpret_cast<void*>(&hkOnFishingStageChange),
            reinterpret_cast<void**>(&oOnFishingStageChange)
        );

        success &= HookManager::CreateHook(
            base + Offsets::FishingSuccess,
            reinterpret_cast<void*>(&hkFishingSuccess),
            reinterpret_cast<void**>(&oFishingSuccess)
        );

        return success;
    }

    void Shutdown() {
        // Release mouse if held
        if (s_mouseHeld) {
            HoldMouse(false);
        }
        s_inQTE = false;

        uintptr_t base = Globals::gameAssemblyBase;
        if (base == 0) return;

        HookManager::RemoveHook(base + Offsets::CastingFishingRod);
        HookManager::RemoveHook(base + Offsets::ChangeFishingStage);
        HookManager::RemoveHook(base + Offsets::GetFishingInputPressed);
        HookManager::RemoveHook(base + Offsets::UpdateFishMove);
        HookManager::RemoveHook(base + Offsets::OnFishingStageChange);
        HookManager::RemoveHook(base + Offsets::FishingSuccess);
    }
}
