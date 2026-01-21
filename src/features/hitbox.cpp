#include "hitbox.h"
#include "../core/hooks.h"
#include "../offsets.h"
#include "../globals.h"
#include <cstdint>

namespace Hitbox {
    // Vector3 structure
    struct Vector3 {
        float x, y, z;
    };

    // Quaternion structure
    struct Quaternion {
        float x, y, z, w;
    };

    // Function type - doHitTest has many parameters
    // int doHitTest(void* this, void* attacker, void* source, void* ownerData,
    //               void* hitData, Vector3 hitPos, Quaternion hitRot,
    //               int hitMask, void** hitInfos, float hitScale, bool isInDodge)
    using DoHitTestFn = int(__fastcall*)(
        void* thisPtr,
        void* attacker,
        void* source,
        void* ownerData,
        void* hitData,
        Vector3 hitPos,
        Quaternion hitRot,
        int hitMask,
        void** hitInfos,
        float hitScale,
        bool isInDodge
    );

    // Original function
    static DoHitTestFn oDoHitTest = nullptr;

    // Thread-local context for storing original values
    struct HitContext {
        void* hitData;
        float origP1, origP2, origP3;
        float origYMin, origYMax;
        bool modified;
    };
    static thread_local HitContext g_context = {};

    // Helper to read/write floats at offset
    inline float ReadFloat(void* ptr, size_t offset) {
        return *reinterpret_cast<float*>(reinterpret_cast<uintptr_t>(ptr) + offset);
    }

    inline void WriteFloat(void* ptr, size_t offset, float value) {
        *reinterpret_cast<float*>(reinterpret_cast<uintptr_t>(ptr) + offset) = value;
    }

    inline int64_t ReadInt64(void* ptr, size_t offset) {
        return *reinterpret_cast<int64_t*>(reinterpret_cast<uintptr_t>(ptr) + offset);
    }

    // Function type for GetEntity
    using GetEntityFn = void*(__fastcall*)(void* entityMgr, int64_t uuid);

    // Check if attacker is player or player's summon (pet/skill)
    static bool IsPlayerAttack(void* attacker) {
        void* player = Globals::capturedPlayerEntity;
        if (!player) return false;

        // 1. Direct player attack
        if (attacker == player) return true;

        // 2. Summon attack - check topSummonUuid
        void* entityMgr = Globals::capturedEntityMgr;
        auto fnGetEntity = reinterpret_cast<GetEntityFn>(Globals::fnGetEntity);
        if (!entityMgr || !fnGetEntity) return false;

        try {
            int64_t topSummonUuid = ReadInt64(attacker, Offsets::ZEntity::TopSummonUuid);
            if (topSummonUuid != 0) {
                void* summoner = fnGetEntity(entityMgr, topSummonUuid);
                if (summoner && summoner == player) {
                    return true;
                }
            }
        } catch (...) {}

        return false;
    }

    // Hooked function
    static int __fastcall hkDoHitTest(
        void* thisPtr,
        void* attacker,
        void* source,
        void* ownerData,
        void* hitData,
        Vector3 hitPos,
        Quaternion hitRot,
        int hitMask,
        void** hitInfos,
        float hitScale,
        bool isInDodge
    ) {
        g_context.modified = false;

        if (hitData == nullptr || attacker == nullptr)
            goto call_original;

        {
            // Check if attacker is player or player's summon
            bool isPlayerAttack = IsPlayerAttack(attacker);

            // Determine multiplier based on attacker
            float multiplier = 1.0f;
            bool shouldModify = false;

            if (isPlayerAttack && Globals::hitRangeEnabled.load()) {
                // Player attack - expand hitbox
                multiplier = Globals::hitRangeMultiplier.load();
                shouldModify = true;
            } else if (!isPlayerAttack && Globals::enemyHitEnabled.load()) {
                // Enemy attack - shrink hitbox
                multiplier = Globals::enemyHitMultiplier.load();
                shouldModify = true;
            }

            if (shouldModify) {
                // Save original values
                g_context.hitData = hitData;
                g_context.origP1 = ReadFloat(hitData, Offsets::HitData::P1);
                g_context.origP2 = ReadFloat(hitData, Offsets::HitData::P2);
                g_context.origP3 = ReadFloat(hitData, Offsets::HitData::P3);
                g_context.origYMin = ReadFloat(hitData, Offsets::HitData::YMin);
                g_context.origYMax = ReadFloat(hitData, Offsets::HitData::YMax);
                g_context.modified = true;

                // Apply multiplier
                if (g_context.origP1 > 0)
                    WriteFloat(hitData, Offsets::HitData::P1, g_context.origP1 * multiplier);
                if (g_context.origP2 > 0)
                    WriteFloat(hitData, Offsets::HitData::P2, g_context.origP2 * multiplier);
                if (g_context.origP3 > 0)
                    WriteFloat(hitData, Offsets::HitData::P3, g_context.origP3 * multiplier);

                // Apply multiplier to Y range
                WriteFloat(hitData, Offsets::HitData::YMin, g_context.origYMin * multiplier);
                WriteFloat(hitData, Offsets::HitData::YMax, g_context.origYMax * multiplier);
            }
        }

    call_original:
        // Call original
        int result = oDoHitTest(thisPtr, attacker, source, ownerData, hitData,
                                hitPos, hitRot, hitMask, hitInfos, hitScale, isInDodge);

        // Restore original values
        if (g_context.modified && g_context.hitData != nullptr) {
            WriteFloat(g_context.hitData, Offsets::HitData::P1, g_context.origP1);
            WriteFloat(g_context.hitData, Offsets::HitData::P2, g_context.origP2);
            WriteFloat(g_context.hitData, Offsets::HitData::P3, g_context.origP3);
            WriteFloat(g_context.hitData, Offsets::HitData::YMin, g_context.origYMin);
            WriteFloat(g_context.hitData, Offsets::HitData::YMax, g_context.origYMax);
            g_context.hitData = nullptr;
            g_context.modified = false;
        }

        return result;
    }

    bool Initialize(uintptr_t base) {
        return HookManager::CreateHook(
            base + Offsets::DoHitTest,
            reinterpret_cast<void*>(&hkDoHitTest),
            reinterpret_cast<void**>(&oDoHitTest)
        );
    }

    void Shutdown() {
        uintptr_t base = Globals::gameAssemblyBase;
        if (base == 0) return;

        HookManager::RemoveHook(base + Offsets::DoHitTest);
    }
}
