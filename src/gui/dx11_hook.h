#pragma once
#include <d3d11.h>

namespace DX11Hook {
    bool Initialize();
    void Shutdown();

    // Render callback type
    using RenderCallback = void(*)();
    void SetRenderCallback(RenderCallback callback);

    // Get device/context for ImGui
    ID3D11Device* GetDevice();
    ID3D11DeviceContext* GetContext();
}
