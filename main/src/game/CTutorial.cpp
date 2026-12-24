/**
 * @file CTutorial.cpp
 * @brief CTutorial: the base-part vptr store of the global object (0x004BBE20, vtable 0x005D7FBC) and virtual
 *        slot 0, the event handler (0x004BC040).
 */

#include "s4.h"
#include "StoreVtable.hpp"
#include "game/CTutorial.hpp"
#include "CInputProcessor.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/script/CGameScriptManager.hpp"

using game::script::CGameScriptManager;

/* 0x004BBE20 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
void CTutorial::SetVtableOnly()
{
    StoreVtable<kVtable>(reinterpret_cast<void *>(kInstance));
}

void CC_CDECL S4R_CTutorial_SetVtableOnly()
{
    CTutorial::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

int32_t CTutorial::ManagerInt(uint32_t offset)
{
    return GAME_VAR(int32_t, reinterpret_cast<uintptr_t>(CGameScriptManager::OfGameRun()) + offset);
}

/* 0x004BC040 (thiscall, two stack arguments: out, msg; ret 8; returns eax = 0): virtual slot 0.
   The dispatch key is msg->kind (+0x04). Every kind not listed here leaves the slot at once (0x004BC408).
   The script manager is read again at every test, as the original does (its fields are the ints of ManagerInt).
   Each handler ends with "return 0"; there is no other exit value. The unnamed script-manager fields are
   written by their offset in the comments. Not reproduced: nothing (no EH frame in this slot). */
int32_t CTutorial::HandleEvent(int32_t *out, const Message *msg)
{
    switch (msg->kind) {
    case 0x09: /* 0x004BC0DB: a selected object with flag 1 and the manager's int +0x280 > 0: FireEvent(9) */
        if (game::CInputProcessor::AnySelectedFlag1() == 0) break;
        if (ManagerInt(0x280) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x09);
        break;

    case 0x0B: /* 0x004BC085: only for a == 0x20 and while the global byte 0x007B42A8 is 0 */
        if (msg->a != 0x20) break;
        if (GAME_VAR(uint8_t, 0x007B42A8) != 0) break;
        GAME_VAR(uint8_t, 0x007B42A8) = 1; /* set before the next test, so it stays 1 when the test fails */
        if (ManagerInt(0x1F8) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x07);
        break;

    case 0x12: /* 0x004BC32B: out[1] = b; and +0x418 > 0: FireEvent(0x0F, b). Also reached by kind 0x25D */
    case engine::EvnEventType::kZoom:
        out[1] = msg->b;
        if (ManagerInt(0x418) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x0F, msg->b);
        break;

    case 0x14: /* 0x004BC0C4: only for a == 0x20, clears the global byte 0x007B42A8 */
        if (msg->a != 0x20) break;
        GAME_VAR(uint8_t, 0x007B42A8) = 0;
        break;

    case 0x6A: /* 0x004BC10D: +0x45C > 0: FireEvent(0x10, a); then, again, FireEvent(0x10, 0x425) (the 0x199 case) */
        if (ManagerInt(0x45C) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x10, msg->a);
        if (ManagerInt(0x45C) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x10, 0x425);
        break;

    case 0x192: /* 0x004BC2DF: +0x45C > 0: FireEvent(0x10, 0). Also reached by kind 0x25A */
    case engine::EvnEventType::kInfoPanelHide:
        if (ManagerInt(0x45C) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x10, 0);
        break;

    case 0x193: { /* 0x004BC1D0: sel = the 0x4BC620 word; +0x3D4 > 0: FireEvent(0x0E, sel) */
        const int32_t sel = game::CInputProcessor::SelectedFlag8Word();
        if (ManagerInt(0x3D4) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x0E, sel);
        break;
    }

    case 0x195: { /* 0x004BC19A: only when a != 0; sel; +0x2C4 > 0: FireEvent(0x0A, sel) */
        if (msg->a == 0) break;
        const int32_t sel = game::CInputProcessor::SelectedFlag8Word();
        if (ManagerInt(0x2C4) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x0A, sel);
        break;
    }

    case 0x197: { /* 0x004BC16F: sel; +0x308 > 0: FireEvent(0x0B, sel) */
        const int32_t sel = game::CInputProcessor::SelectedFlag8Word();
        if (ManagerInt(0x308) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x0B, sel);
        break;
    }

    case 0x199: /* 0x004BC12C (the second half of 0x4BC10D): +0x45C > 0: FireEvent(0x10, 0x425) */
        if (ManagerInt(0x45C) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x10, 0x425);
        break;

    case 0x1A3: /* 0x004BC1FB: +0x56C > 0: FireEvent(0x14) */
        if (ManagerInt(0x56C) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x14);
        break;

    case 0x1AC: /* 0x004BC21C: SetGlobalNumber("gActiveMenu", (signed byte at 0x00793FB0) + 0xD60); no test */
        CGameScriptManager::OfGameRun()->SetGlobalNumber("gActiveMenu", static_cast<int32_t>(GAME_VAR(int8_t, 0x00793FB0)) + 0xD60);
        break;

    /* 0x004BC297: SetGlobalNumber("gActiveMenu", kind * 8) (no test), then +0x528 > 0: FireEvent(0x13, kind * 8, a, b) */
    case 0x1AD: case 0x1AE: case 0x1AF: case 0x1B0: case 0x1B1: case 0x1B2:
    case 0x1C1: case 0x1C2: case 0x1C3: case 0x1C4: case 0x1C5: case 0x1C6:
    case 0x1C7: case 0x1C8: case 0x1C9: case 0x1CA: case 0x1CB: {
        const int32_t scaled = msg->kind * 8;
        CGameScriptManager::OfGameRun()->SetGlobalNumber("gActiveMenu", scaled);
        if (ManagerInt(0x528) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x13, scaled, msg->a, msg->b);
        break;
    }

    case 0x1B5: /* 0x004BC272: +0x23C > 0: FireEvent(8, b) */
        if (ManagerInt(0x23C) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x08, msg->b);
        break;

    case 0x1CE: /* 0x004BC302: +0x5B0 > 0: FireEvent(0x15, a, b) */
        if (ManagerInt(0x5B0) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x15, msg->a, msg->b);
        break;

    case 0x275: /* 0x004BC397: +0x45C > 0: FireEvent(0x10, 0x6B0) */
        if (ManagerInt(0x45C) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x10, 0x6B0);
        break;

    case 0x276: /* 0x004BC371: +0x45C > 0: FireEvent(0x10, 0x6AF) */
        if (ManagerInt(0x45C) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x10, 0x6AF);
        break;

    case engine::EvnEventType::kChangeWorkingArea: { /* 0x004BC3B9: sel; +0x390 > 0: FireEvent(0x0D, sel) */
        const int32_t sel = game::CInputProcessor::SelectedFlag8Word();
        if (ManagerInt(0x390) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x0D, sel);
        break;
    }

    case engine::EvnEventType::kSwitchBuildingStatus: { /* 0x004BC3E7: sel; +0x34C > 0: FireEvent(0x0C, sel) */
        const int32_t sel = game::CInputProcessor::SelectedFlag8Word();
        if (ManagerInt(0x34C) > 0) CGameScriptManager::OfGameRun()->FireEvent(0x0C, sel);
        break;
    }

    default: /* 0x004BC408 */
        break;
    }
    return 0;
}

int32_t CC_THISCALL S4R_CTutorial_HandleEvent(CTutorial *self, int32_t *out, const CTutorial::Message *msg)
{
    const int32_t result = self->HandleEvent(out, msg);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x004BC6D0 (cdecl, no arguments; ret 0): the state globals are cleared, in the original's order. The rep stosd writes the
   0x5D dwords at 0x7B4120 with eax = 0; eax is still 0 at the ret, so the port returns 0. */
int32_t CTutorial::ClearStateTables()
{
    GAME_VAR(uint32_t, 0x007B4298) = 0;
    GAME_VAR(uint32_t, 0x007B429C) = 0;
    uint32_t *const table = reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(0x007B4120));
    for (int k = 0; k < 0x5D; ++k)
        table[k] = 0;
    GAME_VAR(uint32_t, 0x007B42A0) = 0;
    GAME_VAR(uint32_t, 0x007B42A4) = 0;
    return 0;
}

/* 0x004BC020 (cdecl, no arguments; ret 0): the GUI object is resized with (-1, -1, -1, -1) (the stdcall export, which takes the
   object first). */
void CTutorial::ResetGuiSize()
{
    engine::IGuiEngine::Current()->Resize(-1, -1, -1, -1);
}

int32_t CC_CDECL S4R_CTutorial_ClearStateTables()
{
    const int32_t result = CTutorial::ClearStateTables();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_CDECL S4R_CTutorial_ResetGuiSize()
{
    CTutorial::ResetGuiSize();
    S4R_NO_TAIL_JUMP();
}

/* 0x004BBFD0 (thiscall, no arguments; ret 0): the teardown, in the original's order. The GUI and event engine calls are the
   stdcall imports of the original (the GUI object is the global at 0xA32A0C). The original's EH frame is not reproduced: the
   body does not raise. */
void CTutorial::Teardown()
{
    unknown04 = 0;
    ClearStateTables();
    ResetGuiSize();
    ((void (CC_STDCALL *)(engine::IGuiEngine *, int, bool))IAT_PTR(0x005C12B0))(engine::IGuiEngine::Current(), 0x24, false);
    ((void (CC_STDCALL *)(engine::IGuiEngine *, void *))IAT_PTR(0x005C12C0))(engine::IGuiEngine::Current(), nullptr);
    engine::IEventEngine::Current()->UnRegisterHandle(reinterpret_cast<void *>(static_cast<uintptr_t>(kInstance)));
}

void CC_THISCALL S4R_CTutorial_Teardown(CTutorial *self)
{
    self->Teardown();
    S4R_NO_TAIL_JUMP();
}

/* 0x004BC7D0 (cdecl, one stack argument; ret 0): when index < 0x16, bit (index & 0x1F) of the dword at 0x007B42A4 is set. The
   word index >> 5 is always 0 here. Other index values change nothing. */
void CTutorial::SetFlag22(uint32_t index)
{
    if (index < 0x16)
        GAME_VAR(uint32_t, 0x007B42A4) |= 1u << (index & 0x1F);
}

/* 0x004BC800 and 0x004BC840 (stdcall, one stack argument; ret 4): when index < 0xB8B, bit (index & 0x1F) of the dword
   0x007B4120 + 4 * (index >> 5) is cleared. The two addresses hold the same body. */
void CTutorial::ClearFlag(uint32_t index)
{
    if (index >= 0xB8B)
        return;
    uint32_t *const table = reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(0x007B4120));
    table[index >> 5] &= ~(1u << (index & 0x1F));
}

void CC_CDECL S4R_CTutorial_SetFlag22(uint32_t index)
{
    CTutorial::SetFlag22(index);
    S4R_NO_TAIL_JUMP();
}

void CC_STDCALL S4R_CTutorial_ClearFlag(uint32_t index)
{
    CTutorial::ClearFlag(index);
    S4R_NO_TAIL_JUMP();
}
