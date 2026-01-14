#pragma once
#include <d3d11.h>

namespace Menu {
    bool Initialize(ID3D11Device* device, ID3D11DeviceContext* context);
    void Shutdown();
    void Render();
    void Toggle();
    bool IsVisible();
}
