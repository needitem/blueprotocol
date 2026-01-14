#pragma once
#include <cstdint>

namespace AutoCollect {
    bool Initialize(uintptr_t gameAssemblyBase);
    void Shutdown();
}
