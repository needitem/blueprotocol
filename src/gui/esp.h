#pragma once
#include <cstdint>

namespace ESP {
    bool Initialize(uintptr_t gameAssemblyBase);
    void Shutdown();
    void Render();
    void Update();
}
