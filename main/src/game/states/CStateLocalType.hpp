/* game/states/CStateLocalType.hpp - part of the rebuilt S4_Main.exe */
#pragma once

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* a single-player state of CStateLocalType.cpp: created by its factory (the address the state list
 * stores, hooked), keeps the size of the original and has its own vtable */
namespace game::states::campaigns {
class CStateLocalType final : public CGameState {      /* "Single Player" screen (dialog 7); 4 bytes, vtable 0x5D9808 */
public:

    static uint8_t &RenderInit() { static uint8_t value{}; return value; }
    static DWORD &LastRender() { static DWORD value{}; return value; }

    explicit CStateLocalType(int param);           /* 0x4d45c0 */
    ~CStateLocalType() override;                   /* 0x4d4650 (deleting: 0x4d4630) */
    bool Run() override;                           /* 0x4d4930 */
    bool HandleEvent(const engine::CEvn_Event *ev) override; /* 0x4d46a0 */
    void Open();                                   /* 0x4d49a0 */
    static CGameState *CC_CDECL Create(int param); /* 0x4d4560 */
};
}
::game::states::campaigns::CStateLocalType *CC_THISCALL S4R_CStateLocalType_ctor(::game::states::campaigns::CStateLocalType *self, int param);
::game::states::campaigns::CStateLocalType *CC_THISCALL S4R_CStateLocalType_DeletingDtor(::game::states::campaigns::CStateLocalType *self, int flags);
void CC_THISCALL S4R_CStateLocalType_dtor(::game::states::campaigns::CStateLocalType *self);
bool CC_THISCALL S4R_CStateLocalType_Run(::game::states::campaigns::CStateLocalType *self);
bool CC_THISCALL S4R_CStateLocalType_HandleEvent(::game::states::campaigns::CStateLocalType *self, const engine::CEvn_Event *ev);
void CC_THISCALL S4R_CStateLocalType_Open(::game::states::campaigns::CStateLocalType *self);

/* CStateLocalType.cpp */
bool  CC_CDECL    S4R_LocalTypeDialogProc(int event, int ctrl, int param);                    /* 0x53cad0 */
void  CC_CDECL    S4R_InitLocalTypeDialog();                                                  /* 0x53ca30 */
