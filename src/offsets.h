#pragma once
#include <cstdint>

namespace Offsets {
    // ============================================================
    // GameAssembly.dll RVA Offsets
    // ============================================================
    // [HOOK] = Needs function hooking
    // [CALL] = Direct call only (no hook)
    // ============================================================

    // ============ Movement - ZActorMoveBase ============
    // [HOOK] float GetWalkSpeed(void* entity) - multiply return
    constexpr uintptr_t GetWalkSpeed = 0x4D85B70;
    // [HOOK] float GetRunSpeed(void* entity) - multiply return
    constexpr uintptr_t GetRunSpeed = 0x4D85C20;
    // [HOOK] float GetDashSpeed(void* entity) - multiply return
    constexpr uintptr_t GetDashSpeed = 0x4D85CD0;

    // ============ Jump - ParkourJumpConfig ============
    // [HOOK] float GetVerVelocity(void* cfg, int type) - multiply return
    constexpr uintptr_t GetVerVelocity = 0x4D873D0;

    // ============ Attack Speed - ZSkillActionMgr ============
    // [HOOK] float GetSkillSpeed(void* mgr, int skillId) - multiply return
    constexpr uintptr_t GetSkillSpeed = 0x4AFC4B0;

    // ============ Dodge - ActorRushState ============
    // [HOOK] int RushCanEnter(void* state, int type) - return 0 for infinite
    constexpr uintptr_t RushCanEnter = 0x4CCED30;

    // ============ Stamina - ZEnergyMgr ============
    // [HOOK] void ConsumeEnergy(void*, int, int, int) - skip call for infinite
    constexpr uintptr_t ConsumeEnergy = 0x4D5AED0;
    // [HOOK] float GetContinuedChangeVal(void*) - return 0 for no drain
    constexpr uintptr_t GetContinuedChangeVal = 0x4D5BD40;

    // ============ Skill Gauge - ZBattleCfg ============
    // [HOOK] int GetBattleResByKey(void*, int key) - return 0 for skill=1006
    constexpr uintptr_t GetBattleResByKey = 0x4C77A90;

    // ============ Hit Test - ZHitMgr ============
    // [HOOK] void DoHitTest(HitData*, ...) - modify HitData for range expand
    constexpr uintptr_t DoHitTest = 0x4AE6140;

    // ============ Damage - Block Hit Sync ============
    // [HOOK] void SyncUserBeHitInfo(void*, void* hitInfos) - block to prevent damage
    constexpr uintptr_t SyncUserBeHitInfo = 0x5191360;

    // ============ Entity - ZEntityMgr ============
    // [HOOK] void* GetPlayerEntity(void* entityMgr) - capture player & entityMgr
    // Note: Hooked by ESP, shared via Globals::capturedPlayerEntity/capturedEntityMgr
    constexpr uintptr_t GetPlayerEntity = 0x4D6D9D0;
    // [CALL] void* GetEntity(void* entityMgr, int64 uuid) - get entity by uuid
    constexpr uintptr_t GetEntity = 0x4D73350;
    // [CALL] void GetVirtualPos(Vector3* out, void* entity)
    constexpr uintptr_t GetVirtualPos = 0x4BF8DB0;

    // ============ Interaction - InteractionMgr ============
    // [HOOK] int CheckValid(void* checkObj) - bypass OutOfRange, auto collect
    constexpr uintptr_t CheckValid = 0x4E17150;
    // [CALL] void BeginInteraction(void* mgr, uint64 uuid, int cfgId, int templateId)
    constexpr uintptr_t BeginInteraction = 0x4E20960;
    // [HOOK] Capture InteractionMgr from first arg
    constexpr uintptr_t InteractionServer = 0x4E20A20;
    constexpr uintptr_t DoInteractionWithoutCheck = 0x4E1DCE0;
    constexpr uintptr_t BeginPlayerInteractionStage = 0x4E22300;

    // ============ Camera - UnityEngine.Camera ============
    // [CALL] void* Camera.get_main()
    constexpr uintptr_t CameraGetMain = 0x6491B60;
    // [CALL] void get_worldToCameraMatrix_Injected(void* camera, Matrix4x4* out)
    constexpr uintptr_t GetViewMatrix = 0x6493D40;
    // [CALL] void get_projectionMatrix_Injected(void* camera, Matrix4x4* out)
    constexpr uintptr_t GetProjMatrix = 0x6493E00;

    // ============ Fishing - PlayerFishingSystem ============
    // [HOOK] void CastingFishingRod(void*, int fishId, int waitMills, ...) - reduce waitMills
    constexpr uintptr_t CastingFishingRod = 0x4D41830;
    // [HOOK] void changeFishingStage(void*, int stage) - track stage
    constexpr uintptr_t ChangeFishingStage = 0x4D42C80;
    // [HOOK] bool GetPlayerFishingInputPressed(void*) - return true for auto QTE
    constexpr uintptr_t GetFishingInputPressed = 0x4BE7F30;
    // [HOOK] void updateFishMove(void*, float deltaTime) - freeze fish movement
    constexpr uintptr_t UpdateFishMove = 0x440FEF0;
    // [HOOK] void onFishingStageChange(void*, int) - capture floatSystem ptr
    constexpr uintptr_t OnFishingStageChange = 0x4411550;
    // [HOOK] void FishingSuccess(void*, int fishSize) - track catch
    constexpr uintptr_t FishingSuccess = 0x4D41DB0;

    // ============ Fishing Stage Enum ============
    namespace FishingStage {
        constexpr int WaitRod = 0;
        constexpr int Ready = 1;
        constexpr int Casting = 2;
        constexpr int CastingWait = 3;
        constexpr int BiteHook = 4;
        constexpr int WaitHarvesting = 5;
        constexpr int Miss = 6;
        constexpr int Cancel = 7;
        constexpr int Hit = 8;
        constexpr int Control = 9;
        constexpr int PullUp = 10;
        constexpr int QteEnd = 11;
        constexpr int FinishShowStart = 12;
        constexpr int FinishShowLoop = 13;
        constexpr int FinishShowEnd = 14;
        constexpr int Leave = 15;
    }

    // ============ FloatSystem Structure Offsets ============
    namespace FloatSystem {
        constexpr size_t FishMoving = 0x78;     // bool
        constexpr size_t FishMoveType = 0x80;   // int
    }

    // ============ HitData Structure Offsets ============
    namespace HitData {
        constexpr size_t HitArea = 0x38;
        constexpr size_t OffsetX = 0x3C;
        constexpr size_t OffsetY = 0x40;
        constexpr size_t OffsetZ = 0x44;
        constexpr size_t P1 = 0x48;
        constexpr size_t P2 = 0x4C;
        constexpr size_t P3 = 0x50;
        constexpr size_t YMin = 0x64;
        constexpr size_t YMax = 0x68;
    }

    // ============ InteractionCheck Structure Offsets ============
    namespace InteractionCheck {
        constexpr size_t Host = 0x10;           // ZEntity*
        constexpr size_t Template = 0x20;       // InteractionTemplate*
    }

    // ============ InteractionTemplate Structure Offsets ============
    namespace InteractionTemplate {
        constexpr size_t CfgId = 0x1C;          // int
        constexpr size_t HostUuid = 0x40;       // uint64
    }

    // ============ EntityMgr Structure Offsets ============
    namespace EntityMgr {
        constexpr size_t EntityDict = 0x80;     // Dictionary<int, ZEntity>
    }

    // ============ ZEntity Structure Offsets ============
    namespace ZEntity {
        constexpr size_t Uuid = 0xC0;           // int64
        constexpr size_t EntId = 0xD0;          // int
        constexpr size_t BaseId = 0xE0;         // int
        constexpr size_t SummonUuid = 0xE8;     // int64
        constexpr size_t TopSummonUuid = 0xF0;  // int64 - top summoner uuid
    }
}
