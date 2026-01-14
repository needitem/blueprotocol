#include "hotkeys.h"
#include "../globals.h"
#include <Windows.h>

namespace Hotkeys {
    void ProcessInput() {
        // Numpad 1: Speed Toggle (1x <-> 2x)
        if (GetAsyncKeyState(VK_NUMPAD1) & 1) {
            float current = Globals::speedMultiplier.load();
            Globals::speedMultiplier.store(current == 1.0f ? 2.0f : 1.0f);
        }

        // Numpad 2: Jump Toggle (1x <-> 1.5x)
        if (GetAsyncKeyState(VK_NUMPAD2) & 1) {
            float current = Globals::jumpMultiplier.load();
            Globals::jumpMultiplier.store(current == 1.0f ? 1.5f : 1.0f);
        }

        // Numpad 3: Infinite Dodge Toggle
        if (GetAsyncKeyState(VK_NUMPAD3) & 1) {
            Globals::infiniteDodge.store(!Globals::infiniteDodge.load());
        }

        // Numpad 4: Infinite Stamina Toggle
        if (GetAsyncKeyState(VK_NUMPAD4) & 1) {
            Globals::infiniteStamina.store(!Globals::infiniteStamina.load());
        }

        // Numpad 5: Attack Speed Toggle (1x <-> 2x)
        if (GetAsyncKeyState(VK_NUMPAD5) & 1) {
            float current = Globals::atkSpeedMultiplier.load();
            Globals::atkSpeedMultiplier.store(current == 1.0f ? 2.0f : 1.0f);
        }

        // Numpad 6: Skill Gauge Bypass Toggle
        if (GetAsyncKeyState(VK_NUMPAD6) & 1) {
            Globals::skillGaugeBypass.store(!Globals::skillGaugeBypass.load());
        }

        // Numpad 7: Hit Range Toggle (off <-> 5x)
        if (GetAsyncKeyState(VK_NUMPAD7) & 1) {
            Globals::hitRangeEnabled.store(!Globals::hitRangeEnabled.load());
        }

        // Numpad 8: Increase Speed (+ 0.5x)
        if (GetAsyncKeyState(VK_NUMPAD8) & 1) {
            float current = Globals::speedMultiplier.load();
            Globals::speedMultiplier.store(current + 0.5f);
        }

        // Numpad 9: Decrease Speed (- 0.5x, min 1.0)
        if (GetAsyncKeyState(VK_NUMPAD9) & 1) {
            float current = Globals::speedMultiplier.load();
            if (current > 1.0f) {
                Globals::speedMultiplier.store(current - 0.5f);
            }
        }

        // END: Unload DLL
        if (GetAsyncKeyState(VK_END) & 1) {
            Globals::running.store(false);
        }
    }
}
