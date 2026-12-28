/* CGame_InitNetwork_Construct.cpp - CGame_InitNetwork::Construct (0x573700) and the factory CGame_InitNetwork::Create (0x5736A0) */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "CGame_InitNetwork.hpp"
#include "UnwindGuard.hpp"
#include "msvc6_string.h"
#include "config/CConfigManager.hpp"
#include "game/CGameSettings.hpp"
#include "game/net/CNetGame.hpp"
using game::CGameSettings;
using game::net::CNetGame;
using msvc6::MsvcString;

static_assert(sizeof(CGame_InitNetwork) == 4, "CGame_InitNetwork is the 4-byte object of the factory (game_new(4))");

/* 0x573700 (thiscall, one stack argument: the ini name, a const char * or null; ret 4; returns this in eax).
   Stores the vtable 0x603D50 first. With an ini name: the settings object (CGameSettings::Current, 0x7B65C0) is made when it
   is missing; the network object (CNetGame::Current, 0xA32A38) is made with flag 1 and started with (true, 0, 0, the name).
   Without one: COMMANDLINE/gamemode from the configuration (default "normal") is compared with "normal"; when they are equal
   the network object is made with flag 0 and started with (true, 0, 0, null), else nothing more happens. The original's
   argument byte that it stores into the default string's first byte (the allocator object, which has no value) is not
   reproduced. The original's exception frame (its cleanup states) is kept for the two strings only; the objects made here
   are not freed on an exception, as the helpers they call do not throw on these paths. */
CGame_InitNetwork *CGame_InitNetwork::Construct(const char *iniName)
{
    vptr = reinterpret_cast<const void *>(EXE_ADDRESS(0x00603D50));

    if (iniName != nullptr) {
        if (CGameSettings::Current() == nullptr) {
            void *settingsBlock = game_new(0x4C4);
            CGameSettings *settings = nullptr;
            if (settingsBlock != nullptr)
                settings = new (settingsBlock) CGameSettings();
            CGameSettings::Current() = settings;
        }

        void *netBlock = game_new(0x18);
        CNetGame *net = nullptr;
        if (netBlock != nullptr)
            net = static_cast<CNetGame *>(S4R_CNetGame_ctor(static_cast<CNetGame *>(netBlock), true));
        CNetGame::Current() = net;
        /* bug of the original kept: a failed allocation still starts the null object */
        S4R_CNetGame_Start(net, true, 0, 0, iniName);
        return this;
    }

    MsvcString expectedMode;
    expectedMode.Init("normal");
    msvc6::UnwindGuard releaseExpected([&expectedMode] { expectedMode.Free(); });

    MsvcString defaultMode;
    defaultMode.Init("normal");
    msvc6::UnwindGuard releaseDefault([&defaultMode] { defaultMode.Free(); });

    MsvcString modeValue;
    config::CConfigManager::Current()->GetString(&modeValue, "COMMANDLINE", "gamemode", &defaultMode);
    msvc6::UnwindGuard releaseValue([&modeValue] { modeValue.Free(); });

    const bool modeIsNormal = MSVCP60_EqStr(&modeValue, &expectedMode);
    releaseValue.Dismiss();
    modeValue.Free();
    releaseDefault.Dismiss();
    defaultMode.Free();
    releaseExpected.Dismiss();
    expectedMode.Free();

    if (!modeIsNormal)
        return this;

    void *netBlock = game_new(0x18);
    CNetGame *net = nullptr;
    if (netBlock != nullptr)
        net = static_cast<CNetGame *>(S4R_CNetGame_ctor(static_cast<CNetGame *>(netBlock), false));
    CNetGame::Current() = net;
    S4R_CNetGame_Start(net, true, 0, 0, nullptr);
    return this;
}

/* 0x5736A0 (cdecl, one stack argument: the ini name; ret 0; returns the new object in eax, or null when the block is not
   allocated). game_new(4), then Construct. The original's handler frees the block when the constructor throws: the same
   block is freed by an unwind guard here, and the guard is dismissed once Construct returns. */
CGame_InitNetwork *CGame_InitNetwork::Create(const char *iniName)
{
    void *block = game_new(sizeof(CGame_InitNetwork));
    if (block == nullptr)
        return nullptr;
    msvc6::UnwindGuard releaseBlock([block] { game_delete(block); });
    CGame_InitNetwork *const object = static_cast<CGame_InitNetwork *>(block)->Construct(iniName);
    releaseBlock.Dismiss();
    return object;
}

CGame_InitNetwork *CC_THISCALL S4R_CGame_InitNetwork_Construct(CGame_InitNetwork *self, const char *iniName)
{
    CGame_InitNetwork *const result = self->Construct(iniName);
    S4R_NO_TAIL_JUMP();
    return result;
}

CGame_InitNetwork *CC_CDECL S4R_CGame_InitNetwork_Create(const char *iniName)
{
    CGame_InitNetwork *const result = CGame_InitNetwork::Create(iniName);
    S4R_NO_TAIL_JUMP();
    return result;
}
