#include "dx11_hook.h"
#include "../core/hooks.h"
#include <dxgi.h>
#include <d3d11.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

namespace DX11Hook {
    // Types
    using PresentFn = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT);
    using ResizeBuffersFn = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);

    // State
    static PresentFn oPresent = nullptr;
    static ResizeBuffersFn oResizeBuffers = nullptr;
    static ID3D11Device* g_device = nullptr;
    static ID3D11DeviceContext* g_context = nullptr;
    static ID3D11RenderTargetView* g_renderTargetView = nullptr;
    static RenderCallback g_renderCallback = nullptr;
    static bool g_initialized = false;

    // Forward declarations
    static HRESULT __stdcall hkPresent(IDXGISwapChain* swapChain, UINT syncInterval, UINT flags);
    static HRESULT __stdcall hkResizeBuffers(IDXGISwapChain* swapChain, UINT bufferCount, UINT width, UINT height, DXGI_FORMAT format, UINT flags);

    static void CreateRenderTarget(IDXGISwapChain* swapChain) {
        ID3D11Texture2D* backBuffer = nullptr;
        swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer);
        if (backBuffer) {
            g_device->CreateRenderTargetView(backBuffer, nullptr, &g_renderTargetView);
            backBuffer->Release();
        }
    }

    static void CleanupRenderTarget() {
        if (g_renderTargetView) {
            g_renderTargetView->Release();
            g_renderTargetView = nullptr;
        }
    }

    static HRESULT __stdcall hkPresent(IDXGISwapChain* swapChain, UINT syncInterval, UINT flags) {
        if (!g_initialized) {
            if (SUCCEEDED(swapChain->GetDevice(__uuidof(ID3D11Device), (void**)&g_device))) {
                g_device->GetImmediateContext(&g_context);
                CreateRenderTarget(swapChain);
                g_initialized = true;
            }
        }

        if (g_initialized && g_renderCallback) {
            g_context->OMSetRenderTargets(1, &g_renderTargetView, nullptr);
            g_renderCallback();
        }

        return oPresent(swapChain, syncInterval, flags);
    }

    static HRESULT __stdcall hkResizeBuffers(IDXGISwapChain* swapChain, UINT bufferCount, UINT width, UINT height, DXGI_FORMAT format, UINT flags) {
        CleanupRenderTarget();
        HRESULT hr = oResizeBuffers(swapChain, bufferCount, width, height, format, flags);
        CreateRenderTarget(swapChain);
        return hr;
    }

    static uintptr_t* GetSwapChainVTable() {
        // Create dummy window
        WNDCLASSEXW wc = { sizeof(WNDCLASSEXW), CS_CLASSDC, DefWindowProcW, 0, 0,
                          GetModuleHandleW(nullptr), nullptr, nullptr, nullptr, nullptr,
                          L"DX11Dummy", nullptr };
        RegisterClassExW(&wc);
        HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW,
                                     0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);

        // Create dummy device and swap chain
        DXGI_SWAP_CHAIN_DESC scd = {};
        scd.BufferCount = 1;
        scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        scd.OutputWindow = hwnd;
        scd.SampleDesc.Count = 1;
        scd.Windowed = TRUE;
        scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

        IDXGISwapChain* swapChain = nullptr;
        ID3D11Device* device = nullptr;
        ID3D11DeviceContext* context = nullptr;

        D3D_FEATURE_LEVEL featureLevel;
        if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
                                                  nullptr, 0, D3D11_SDK_VERSION, &scd,
                                                  &swapChain, &device, &featureLevel, &context))) {
            DestroyWindow(hwnd);
            UnregisterClassW(wc.lpszClassName, wc.hInstance);
            return nullptr;
        }

        // Get vtable
        uintptr_t* vtable = *reinterpret_cast<uintptr_t**>(swapChain);

        // Cleanup
        swapChain->Release();
        device->Release();
        context->Release();
        DestroyWindow(hwnd);
        UnregisterClassW(wc.lpszClassName, wc.hInstance);

        return vtable;
    }

    bool Initialize() {
        uintptr_t* vtable = GetSwapChainVTable();
        if (!vtable) return false;

        // Present is at index 8, ResizeBuffers at index 13
        bool success = true;
        success &= HookManager::CreateHook(vtable[8], reinterpret_cast<void*>(&hkPresent),
                                            reinterpret_cast<void**>(&oPresent));
        success &= HookManager::CreateHook(vtable[13], reinterpret_cast<void*>(&hkResizeBuffers),
                                            reinterpret_cast<void**>(&oResizeBuffers));

        if (success) {
            HookManager::EnableHook(vtable[8]);
            HookManager::EnableHook(vtable[13]);
        }

        return success;
    }

    void Shutdown() {
        CleanupRenderTarget();
        if (g_context) { g_context->Release(); g_context = nullptr; }
        if (g_device) { g_device->Release(); g_device = nullptr; }
        g_initialized = false;
    }

    void SetRenderCallback(RenderCallback callback) {
        g_renderCallback = callback;
    }

    ID3D11Device* GetDevice() { return g_device; }
    ID3D11DeviceContext* GetContext() { return g_context; }
}
