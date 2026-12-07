/* game/states/CStateLocalType.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CSTATELOCALTYPE_HPP
#define S4R_CSTATELOCALTYPE_HPP

#include "msvc6.h"
#include "game/states/CGameState.hpp"

/* a single-player state of CStateLocalType.cpp: created by its factory (the address the state list
 * stores, hooked), keeps the size of the original and has its own vtable */
namespace game::states {
class CStateLocalType : public CGameState {      /* "Single Player" screen (dialog 7); 4 bytes, vtable 0x5D9808 */
public:
    explicit CStateLocalType(int param);           /* 0x4d45c0 */
    ~CStateLocalType() override;                   /* 0x4d4650 (deleting: 0x4d4630) */
    bool Run() override;                           /* 0x4d4930 */
    bool HandleEvent(const CEvn_Event *ev) override; /* 0x4d46a0 */
    void Open();                                   /* 0x4d49a0 */
    static CGameState *CC_CDECL Create(int param); /* 0x4d4560 */
};
}
S4R_STATE_HOOKS(CStateLocalType)

#endif
