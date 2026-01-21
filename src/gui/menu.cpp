#include "menu.h"
#include "esp.h"
#include "../globals.h"

#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

// Forward declare message handler from imgui_impl_win32.cpp
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace Menu {
    static bool g_visible = true;
    static bool g_initialized = false;
    static HWND g_hwnd = nullptr;
    static WNDPROC g_originalWndProc = nullptr;

    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
            return true;

        // Toggle menu with INSERT key
        if (msg == WM_KEYDOWN && wParam == VK_INSERT) {
            Toggle();
            return true;
        }

        return CallWindowProcW(g_originalWndProc, hWnd, msg, wParam, lParam);
    }

    // Callback for EnumWindows
    static BOOL CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam) {
        DWORD processId;
        GetWindowThreadProcessId(hwnd, &processId);
        if (processId == GetCurrentProcessId()) {
            if (IsWindowVisible(hwnd)) {
                *reinterpret_cast<HWND*>(lParam) = hwnd;
                return FALSE; // Stop enumeration
            }
        }
        return TRUE;
    }

    bool Initialize(ID3D11Device* device, ID3D11DeviceContext* context) {
        if (g_initialized) return true;

        // Find game window by process ID
        g_hwnd = nullptr;
        EnumWindows(EnumWindowsProc, reinterpret_cast<LPARAM>(&g_hwnd));

        // Fallback methods
        if (!g_hwnd) {
            g_hwnd = FindWindowW(L"UnrealWindow", nullptr);
        }
        if (!g_hwnd) {
            g_hwnd = FindWindowW(nullptr, L"StarASIA");
        }
        if (!g_hwnd) return false;

        // Hook WndProc
        g_originalWndProc = (WNDPROC)SetWindowLongPtrW(g_hwnd, GWLP_WNDPROC, (LONG_PTR)WndProc);

        // Setup ImGui
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

        // Style
        ImGui::StyleColorsDark();
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 5.0f;
        style.FrameRounding = 3.0f;
        style.Alpha = 0.95f;

        // Initialize backends
        ImGui_ImplWin32_Init(g_hwnd);
        ImGui_ImplDX11_Init(device, context);

        g_initialized = true;
        return true;
    }

    void Shutdown() {
        if (!g_initialized) return;

        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();

        if (g_originalWndProc && g_hwnd) {
            SetWindowLongPtrW(g_hwnd, GWLP_WNDPROC, (LONG_PTR)g_originalWndProc);
        }

        g_initialized = false;
    }

    void Render() {
        if (!g_initialized) return;

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // Always render ESP if enabled
        ESP::Render();

        // Render menu if visible
        if (g_visible) {
            ImGui::SetNextWindowSize(ImVec2(400, 500), ImGuiCond_FirstUseEver);
            ImGui::Begin("StarASIA Trainer", &g_visible, ImGuiWindowFlags_NoCollapse);

            if (ImGui::BeginTabBar("MainTabs")) {
                // Movement Tab
                if (ImGui::BeginTabItem("Movement")) {
                    float speed = Globals::speedMultiplier.load();
                    if (ImGui::SliderFloat("Speed Multiplier", &speed, 1.0f, 10.0f, "%.1fx")) {
                        Globals::speedMultiplier.store(speed);
                    }

                    float jump = Globals::jumpMultiplier.load();
                    if (ImGui::SliderFloat("Jump Multiplier", &jump, 1.0f, 5.0f, "%.1fx")) {
                        Globals::jumpMultiplier.store(jump);
                    }

                    bool dodge = Globals::infiniteDodge.load();
                    if (ImGui::Checkbox("Infinite Dodge", &dodge)) {
                        Globals::infiniteDodge.store(dodge);
                    }

                    bool stamina = Globals::infiniteStamina.load();
                    if (ImGui::Checkbox("Infinite Stamina", &stamina)) {
                        Globals::infiniteStamina.store(stamina);
                    }

                    ImGui::EndTabItem();
                }

                // Combat Tab
                if (ImGui::BeginTabItem("Combat")) {
                    float atk = Globals::atkSpeedMultiplier.load();
                    if (ImGui::SliderFloat("Attack Speed", &atk, 1.0f, 5.0f, "%.1fx")) {
                        Globals::atkSpeedMultiplier.store(atk);
                    }

                    float skill = Globals::skillAtkMultiplier.load();
                    if (ImGui::SliderFloat("Skill Attack Speed", &skill, 1.0f, 5.0f, "%.1fx")) {
                        Globals::skillAtkMultiplier.store(skill);
                    }

                    bool gauge = Globals::skillGaugeBypass.load();
                    if (ImGui::Checkbox("Skill Gauge Bypass", &gauge)) {
                        Globals::skillGaugeBypass.store(gauge);
                    }

                    bool godMode = Globals::godMode.load();
                    if (ImGui::Checkbox("God Mode", &godMode)) {
                        Globals::godMode.store(godMode);
                    }

                    ImGui::Separator();

                    bool hitRange = Globals::hitRangeEnabled.load();
                    if (ImGui::Checkbox("Player Hit Expand", &hitRange)) {
                        Globals::hitRangeEnabled.store(hitRange);
                    }

                    if (hitRange) {
                        float hitMul = Globals::hitRangeMultiplier.load();
                        if (ImGui::SliderFloat("Player Hit Multiplier", &hitMul, 1.0f, 10.0f, "%.1fx")) {
                            Globals::hitRangeMultiplier.store(hitMul);
                        }
                    }

                    ImGui::Separator();

                    bool enemyHit = Globals::enemyHitEnabled.load();
                    if (ImGui::Checkbox("Enemy Hit Shrink", &enemyHit)) {
                        Globals::enemyHitEnabled.store(enemyHit);
                    }

                    if (enemyHit) {
                        float enemyMul = Globals::enemyHitMultiplier.load();
                        if (ImGui::SliderFloat("Enemy Hit Multiplier", &enemyMul, 0.0f, 1.0f, "%.2fx")) {
                            Globals::enemyHitMultiplier.store(enemyMul);
                        }
                    }

                    ImGui::EndTabItem();
                }

                // ESP Tab
                if (ImGui::BeginTabItem("ESP")) {
                    bool espEnabled = Globals::espEnabled.load();
                    if (ImGui::Checkbox("Enable ESP", &espEnabled)) {
                        Globals::espEnabled.store(espEnabled);
                    }

                    if (espEnabled) {
                        ImGui::Separator();

                        bool chest = Globals::espChest.load();
                        if (ImGui::Checkbox("Treasure Chests", &chest)) {
                            Globals::espChest.store(chest);
                        }

                        bool collect = Globals::espCollectibles.load();
                        if (ImGui::Checkbox("Collectibles", &collect)) {
                            Globals::espCollectibles.store(collect);
                        }

                        bool enemy = Globals::espEnemies.load();
                        if (ImGui::Checkbox("Enemies", &enemy)) {
                            Globals::espEnemies.store(enemy);
                        }

                        bool npc = Globals::espNPC.load();
                        if (ImGui::Checkbox("NPCs", &npc)) {
                            Globals::espNPC.store(npc);
                        }

                        ImGui::Separator();

                        float dist = Globals::espMaxDistance.load();
                        if (ImGui::SliderFloat("Max Distance", &dist, 50.0f, 500.0f, "%.0fm")) {
                            Globals::espMaxDistance.store(dist);
                        }

                        bool showDist = Globals::espShowDistance.load();
                        if (ImGui::Checkbox("Show Distance", &showDist)) {
                            Globals::espShowDistance.store(showDist);
                        }

                        bool tracer = Globals::espTracer.load();
                        if (ImGui::Checkbox("Tracer Lines", &tracer)) {
                            Globals::espTracer.store(tracer);
                        }
                    }

                    ImGui::EndTabItem();
                }

                // Auto Collect Tab
                if (ImGui::BeginTabItem("Auto Collect")) {
                    bool autoEnabled = Globals::autoCollectEnabled.load();
                    if (ImGui::Checkbox("Enable Auto Collect", &autoEnabled)) {
                        Globals::autoCollectEnabled.store(autoEnabled);
                    }

                    ImGui::TextWrapped("Automatically collects items within range (NPCs excluded)");
                    ImGui::TextWrapped("First do ONE manual collect to initialize");

                    ImGui::Separator();

                    float autoDist = Globals::autoCollectDistance.load();
                    if (ImGui::SliderFloat("Collect Distance", &autoDist, 1.0f, 15.0f, "%.1fm")) {
                        Globals::autoCollectDistance.store(autoDist);
                    }

                    ImGui::Separator();

                    bool skipHarv = Globals::skipHarvest.load();
                    if (ImGui::Checkbox("Skip Harvest Items", &skipHarv)) {
                        Globals::skipHarvest.store(skipHarv);
                    }
                    ImGui::SameLine();
                    ImGui::TextDisabled("(?)");
                    if (ImGui::IsItemHovered()) {
                        ImGui::SetTooltip("Skip collectibles (BaseId 20M+)\nOnly collect chests");
                    }

                    ImGui::EndTabItem();
                }

                // Fishing Tab
                if (ImGui::BeginTabItem("Fishing")) {
                    bool fishEnabled = Globals::autoFishingEnabled.load();
                    if (ImGui::Checkbox("Enable Auto Fishing", &fishEnabled)) {
                        Globals::autoFishingEnabled.store(fishEnabled);
                    }

                    if (fishEnabled) {
                        ImGui::Separator();

                        bool fastBite = Globals::fastBite.load();
                        if (ImGui::Checkbox("Fast Bite", &fastBite)) {
                            Globals::fastBite.store(fastBite);
                        }
                        ImGui::SameLine();
                        ImGui::TextDisabled("(?)");
                        if (ImGui::IsItemHovered()) {
                            ImGui::SetTooltip("Reduces wait time to 100ms");
                        }

                        bool autoHarvest = Globals::autoHarvest.load();
                        if (ImGui::Checkbox("Auto Harvest Click", &autoHarvest)) {
                            Globals::autoHarvest.store(autoHarvest);
                        }
                        ImGui::SameLine();
                        ImGui::TextDisabled("(?)");
                        if (ImGui::IsItemHovered()) {
                            ImGui::SetTooltip("Auto clicks when fish bites");
                        }

                        bool autoQTE = Globals::autoQTE.load();
                        if (ImGui::Checkbox("Auto QTE", &autoQTE)) {
                            Globals::autoQTE.store(autoQTE);
                        }
                        ImGui::SameLine();
                        ImGui::TextDisabled("(?)");
                        if (ImGui::IsItemHovered()) {
                            ImGui::SetTooltip("Freezes fish + auto input during QTE");
                        }

                        bool autoContinue = Globals::autoContinue.load();
                        if (ImGui::Checkbox("Auto Continue", &autoContinue)) {
                            Globals::autoContinue.store(autoContinue);
                        }
                        ImGui::SameLine();
                        ImGui::TextDisabled("(?)");
                        if (ImGui::IsItemHovered()) {
                            ImGui::SetTooltip("Auto clicks 'Continue Fishing' button");
                        }

                        bool autoReplace = Globals::autoReplaceRod.load();
                        if (ImGui::Checkbox("Auto Replace Rod", &autoReplace)) {
                            Globals::autoReplaceRod.store(autoReplace);
                        }
                        ImGui::SameLine();
                        ImGui::TextDisabled("(?)");
                        if (ImGui::IsItemHovered()) {
                            ImGui::SetTooltip("Auto replaces rod if stuck in Ready\nPress M -> click Use button");
                        }

                        ImGui::Separator();

                        int caught = Globals::fishCaught.load();
                        ImGui::Text("Caught: %d", caught);

                        if (ImGui::Button("Reset Stats")) {
                            Globals::fishCaught.store(0);
                        }
                    }

                    ImGui::EndTabItem();
                }

                // Settings Tab
                if (ImGui::BeginTabItem("Settings")) {
                    ImGui::Text("Hotkeys:");
                    ImGui::BulletText("INSERT - Toggle Menu");
                    ImGui::BulletText("END - Unload DLL");
                    ImGui::BulletText("Numpad 1-7 - Quick Toggles");

                    ImGui::Separator();
                    ImGui::Text("Build: %s %s", __DATE__, __TIME__);

                    if (ImGui::Button("Unload DLL")) {
                        Globals::running.store(false);
                    }

                    ImGui::EndTabItem();
                }

                ImGui::EndTabBar();
            }

            ImGui::End();
        }

        ImGui::EndFrame();
        ImGui::Render();
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    }

    void Toggle() {
        g_visible = !g_visible;
    }

    bool IsVisible() {
        return g_visible;
    }
}
