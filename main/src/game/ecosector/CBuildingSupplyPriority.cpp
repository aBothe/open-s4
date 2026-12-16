/**
 * @file CBuildingSupplyPriority.cpp
 * @brief CBuildingSupplyPriority
 * @details
 *   The constructor 0x488090 (hook): the base part, the vtable, then the tribe's initializer through the jump table 0x4881A4 (0 -> 0x4892A0, 1 -> 0x489970, 2 -> 0x48A290, 3 none, 4 -> 0x48AAF0).
 *   `InitCommon` (0x488B30, hook) and the four tribe initializers (hooks; still machine translations of the original code, with the calls going to the typed map members). The map operations are in `CSupplyKindMap.cpp`, `CSupplyKindTable.cpp`, `SupplyKindEntry.cpp`, `SupplyKindTableEntry.cpp`.
 *   Selftest against the original code: `tools\test\supply_priority_selftest.py`.
 */

/*
 * The constructor's single argument is the tribe (a dword at [esp+4] of the entry; TribeKind). The original reads its low byte twice
 * (al and cl both come from that one dword) for the base's +4 and +5 bytes: kept (see BUGS.md).
 */
#include "s4.h"
#include "game/ecosector/CBuildingSupplyPriority.hpp"
#include "game/ecosector/CSupplyKindMap.hpp"
#include "game/ecosector/CSupplyKindTable.hpp"
#include "game/ecosector/SupplyKindEntry.hpp"
#include "game/ecosector/SupplyKindTableEntry.hpp"

namespace game::ecosector {

namespace {

/* the initializers keep the registers and the stack frame of the original as integers; these name what an address is */
template <class T> T *At(uint32_t address) { return reinterpret_cast<T *>(static_cast<uintptr_t>(address)); }
uint32_t AddressOf(const void *p) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p)); }

typedef SupplyInsertResult<SupplyKindNode>      MapInsertResult;
typedef SupplyInsertResult<SupplyKindTableNode> TableInsertResult;

/* row `kind` of the table = priorities, inserted empty first when it is new */
void SetRow(CSupplyKindTable &table, int kind, const CSupplyKindMap &priorities)
{
    uint8_t functor = 0;
    CSupplyKindMap empty;
    SupplyKindTableEntry entry;
    entry.Construct(&kind, empty.ConstructUnique(&functor, &functor));
    TableInsertResult result;
    CSupplyKindMap &row = table.Insert(&result, &entry)->node->value.priorities;
    entry.priorities.Destroy();
    empty.Destroy();
    row.Assign(&priorities);
}

/* sets priorities[kind], inserted as 0 first when it is new */
void SetPriority(CSupplyKindMap &priorities, int kind, int priority)
{
    const int zero = 0;
    SupplyKindEntry entry;
    MapInsertResult result;
    priorities.Insert(&result, entry.Construct(&kind, &zero))->node->value.priority = priority;
}

/* a row of InitCommon with priorities for the kinds 9, 0x18 and 0xB, read from three globals */
void AddCommonRow(CSupplyKindTable &table, int kind, uintptr_t global9, uintptr_t global18, uintptr_t globalB)
{
    uint8_t functor = 0;
    CSupplyKindMap priorities;
    priorities.Construct(&functor, 0, &functor);
    SetPriority(priorities, 0x9, GAME_VAR(int, global9));
    SetPriority(priorities, 0x18, GAME_VAR(int, global18));
    SetPriority(priorities, 0xB, GAME_VAR(int, globalB));
    SetRow(table, kind, priorities);
    priorities.Destroy();
}

}

/* 0x488B30 */
void CBuildingSupplyPriority::InitCommon()
{
    CSupplyKindTable &table = Table();
    AddCommonRow(table, 0x11, 0x007795B8, 0x00779720, 0x007797E0);
    AddCommonRow(table, 0x0F, 0x00779740, 0x00779780, 0x007794B8);
    AddCommonRow(table, 0x10, 0x00779620, 0x00779538, 0x00779498);
    AddCommonRow(table, 0x0E, 0x007797A0, 0x007796E0, 0x00779660);
    AddCommonRow(table, 0x12, 0x007796C0, 0x007796A0, 0x00779800);

    uint8_t functor = 0;
    CSupplyKindMap priorities;
    priorities.Construct(&functor, 0, &functor);
    SetPriority(priorities, 0x10, GAME_VAR(int, 0x00779640));
    int kind = 9;
    table.At(&kind)->Assign(&priorities);
    priorities.Destroy();

    CSupplyKindMap other;
    other.ConstructUnique(&functor, &functor);
    kind = 0x14;
    *other.At(&kind) = GAME_VAR(int, 0x00779600);
    kind = 0x17;
    table.At(&kind)->Assign(&other);
    other.Destroy();
}

/* 0x488090 (the body, after the hook's prologue): the base part, the vtable, then the tribe's initializer.
 * DarkTribe (3) has no initializer, and a value above 4 is ignored (cmp eax, 4 / ja 0x48818C). */
void CBuildingSupplyPriority::Construct(game::simulation::TribeKind tribe)
{
    ConstructBase((uint8_t)tribe, (uint8_t)tribe);        /* 0x4880A8..0x488147: the base part */
    vtable = VTBL_CBuildingSupplyPriority;                 /* 0x48815B: mov [esi], 0x5D68D4 */

    switch (tribe) {                                       /* 0x488150..0x488163: cmp eax, 4; ja; jmp [eax*4 + 0x4881A4] */
    case game::simulation::TribeKind::Romans: S4R_CBuildingSupplyPriority_InitRomans(this); break;                /* 0x48816A: mov ecx, esi; call 0x4892A0 */
    case game::simulation::TribeKind::Mayans: S4R_CBuildingSupplyPriority_InitMayans(this); break;                /* 0x488173: call 0x489970 */
    case game::simulation::TribeKind::Vikings: S4R_CBuildingSupplyPriority_InitVikings(this); break;                /* 0x48817C: call 0x48A290 */
    case game::simulation::TribeKind::DarkTribe: break;                                         /* 0x48818C: no initializer */
    case game::simulation::TribeKind::Trojans: S4R_CBuildingSupplyPriority_InitTrojans(this); break;                /* 0x488185: call 0x48AAF0 */
    default: break;                                        /* above 4: 0x48818C */
    }
}

}

/* hook entry (0x488090): the constructor is thiscall with one stack argument, so the callee pops 4 (ret 4) */
game::ecosector::CBuildingSupplyPriority *CC_THISCALL S4R_CBuildingSupplyPriority_Construct(game::ecosector::CBuildingSupplyPriority *self,
                                                                                game::simulation::TribeKind tribe)
{
    self->Construct(tribe);
    return self;
}
using game::ecosector::At;
using game::ecosector::AddressOf;
using game::ecosector::CBuildingSupplyPriority;
using game::ecosector::CSupplyKindMap;
using game::ecosector::CSupplyKindTable;
using game::ecosector::MapInsertResult;
using game::ecosector::SupplyKindEntry;
using game::ecosector::SupplyKindNode;
using game::ecosector::SupplyKindTableEntry;
using game::ecosector::SupplyKindTableNode;
using game::ecosector::TableInsertResult;

/* 0x4892A0 Romans (TribeKind 0; the constructor 0x488090 with Romans) */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitRomans(game::ecosector::CBuildingSupplyPriority *self)
{
    alignas(4) uint8_t frame[0x400];
    uint32_t eax = 0, ebx = 0, ecx = AddressOf(self), edx = 0, esi = 0, edi = 0, ebp = 0;
    esi = ecx;                                                             /* 0x004892BC mov */
    At<CBuildingSupplyPriority>(ecx)->InitCommon();  /* 0x004892BE call */
    eax = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x004892C3 lea */
    ebx ^= ebx;                                                            /* 0x004892C7 xor */
    uint32_t p1 = eax;                                                     /* 0x004892C9 push */
    ecx = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x004892CA lea */
    uint32_t p2 = ebx;                                                     /* 0x004892CE push */
    uint32_t p3 = ecx;                                                     /* 0x004892CF push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x004892D0 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p3), (uint8_t)p2, At<const uint8_t>(p1)));  /* 0x004892D4 call */
    edx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x004892D9 lea */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x004892DD lea */
    uint32_t p4 = edx;                                                     /* 0x004892E1 push */
    uint32_t p5 = eax;                                                     /* 0x004892E2 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x004892E3 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(ebx);               /* 0x004892E7 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x14u);             /* 0x004892EB mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebx);               /* 0x004892F3 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p5), At<const int>(p4)));  /* 0x004892F7 call */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x004892FC lea */
    uint32_t p6 = eax;                                                     /* 0x00489300 push */
    uint32_t p7 = ecx;                                                     /* 0x00489301 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489302 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p7), At<const SupplyKindEntry>(p6)));  /* 0x00489306 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048930B mov */
    edx = GAME_VAR(uint32_t, 0x007794DC);                         /* 0x0048930D mov */
    ecx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x00489313 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x00489317 mov */
    eax = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048931A lea */
    uint32_t p8 = eax;                                                     /* 0x0048931E push */
    uint32_t p9 = ecx;                                                     /* 0x0048931F push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489320 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x1Fu);             /* 0x00489324 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p9), At<const uint8_t>(p8)));  /* 0x0048932C call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489331 lea */
    uint32_t p10 = eax;                                                    /* 0x00489335 push */
    uint32_t p11 = edx;                                                    /* 0x00489336 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x00489337 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x1u);                /* 0x0048933B mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p11), At<const CSupplyKindMap>(p10)));  /* 0x00489340 call */
    uint32_t p12 = eax;                                                    /* 0x00489345 push */
    esi = AddressOf(&At<CBuildingSupplyPriority>(esi)->Table());                                                           /* 0x00489346 add */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489349 lea */
    ecx = esi;                                                             /* 0x0048934D mov */
    uint32_t p13 = eax;                                                    /* 0x0048934F push */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x2u);                /* 0x00489350 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p13), At<const SupplyKindTableEntry>(p12)));  /* 0x00489355 call */
    edi = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048935A mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048935C lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x1u);                /* 0x00489360 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489365 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048936A lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(((uint8_t)ebx));      /* 0x0048936E mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489372 call */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489377 lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(edi)->value.priorities);                              /* 0x0048937B lea */
    uint32_t p14 = edx;                                                    /* 0x0048937E push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p14)));  /* 0x0048937F call */
    edi |= 0xFFFFFFFFu;                                                    /* 0x00489384 or */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489387 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048938B mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048938F call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x00489394 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x00489398 lea */
    uint32_t p15 = eax;                                                    /* 0x0048939C push */
    uint32_t p16 = ebx;                                                    /* 0x0048939D push */
    uint32_t p17 = ecx;                                                    /* 0x0048939E push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048939F lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p17), (uint8_t)p16, At<const uint8_t>(p15)));  /* 0x004893A3 call */
    ebp = 0xAu;                                                            /* 0x004893A8 mov */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x3u);              /* 0x004893AD mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x004893B5 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x004893B9 mov */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x004893BD lea */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x004893C1 lea */
    uint32_t p18 = edx;                                                    /* 0x004893C5 push */
    uint32_t p19 = eax;                                                    /* 0x004893C6 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x004893C7 lea */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p19), At<const int>(p18)));  /* 0x004893CB call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x004893D0 lea */
    uint32_t p20 = eax;                                                    /* 0x004893D4 push */
    uint32_t p21 = ecx;                                                    /* 0x004893D5 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x004893D6 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p21), At<const SupplyKindEntry>(p20)));  /* 0x004893DA call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x004893DF mov */
    edx = GAME_VAR(uint32_t, 0x007793FC);                         /* 0x004893E1 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x004893E7 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x004893EB mov */
    eax = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x004893EE lea */
    uint32_t p22 = eax;                                                    /* 0x004893F2 push */
    uint32_t p23 = ecx;                                                    /* 0x004893F3 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x004893F4 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x13u);             /* 0x004893F8 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p23), At<const uint8_t>(p22)));  /* 0x00489400 call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489405 lea */
    uint32_t p24 = eax;                                                    /* 0x00489409 push */
    uint32_t p25 = edx;                                                    /* 0x0048940A push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048940B lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x4u);                /* 0x0048940F mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p25), At<const CSupplyKindMap>(p24)));  /* 0x00489414 call */
    uint32_t p26 = eax;                                                    /* 0x00489419 push */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048941A lea */
    uint32_t p27 = eax;                                                    /* 0x0048941E push */
    ecx = esi;                                                             /* 0x0048941F mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x5u);                /* 0x00489421 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p27), At<const SupplyKindTableEntry>(p26)));  /* 0x00489426 call */
    ecx = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048942B mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x4u);                /* 0x0048942D mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ecx);               /* 0x00489432 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x00489436 lea */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048943A call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048943F lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x3u);                /* 0x00489443 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489448 call */
    edx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x0048944D mov */
    eax = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489451 lea */
    uint32_t p28 = eax;                                                    /* 0x00489455 push */
    ecx = AddressOf(&At<SupplyKindTableNode>(edx)->value.priorities);                              /* 0x00489456 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p28)));  /* 0x00489459 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048945E lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x00489462 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489466 call */
    ecx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048946B lea */
    edx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048946F lea */
    uint32_t p29 = ecx;                                                    /* 0x00489473 push */
    uint32_t p30 = ebx;                                                    /* 0x00489474 push */
    uint32_t p31 = edx;                                                    /* 0x00489475 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489476 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p31), (uint8_t)p30, At<const uint8_t>(p29)));  /* 0x0048947A call */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048947F lea */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x00489483 lea */
    uint32_t p32 = eax;                                                    /* 0x00489487 push */
    uint32_t p33 = ecx;                                                    /* 0x00489488 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489489 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x6u);              /* 0x0048948D mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x00489495 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x00489499 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p33), At<const int>(p32)));  /* 0x0048949D call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x004894A2 lea */
    uint32_t p34 = eax;                                                    /* 0x004894A6 push */
    uint32_t p35 = edx;                                                    /* 0x004894A7 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x004894A8 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p35), At<const SupplyKindEntry>(p34)));  /* 0x004894AC call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x004894B1 mov */
    ecx = GAME_VAR(uint32_t, 0x007795E4);                         /* 0x004894B3 mov */
    edx = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x004894B9 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x004894BD mov */
    eax = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x004894C0 lea */
    uint32_t p36 = edx;                                                    /* 0x004894C4 push */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x14u);             /* 0x004894C5 mov */
    uint32_t p37 = eax;                                                    /* 0x004894CD push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x004894CE lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p37), At<const uint8_t>(p36)));  /* 0x004894D2 call */
    ecx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x004894D7 lea */
    uint32_t p38 = eax;                                                    /* 0x004894DB push */
    uint32_t p39 = ecx;                                                    /* 0x004894DC push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x004894DD lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x7u);                /* 0x004894E1 mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p39), At<const CSupplyKindMap>(p38)));  /* 0x004894E6 call */
    edx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x004894EB lea */
    uint32_t p40 = eax;                                                    /* 0x004894EF push */
    uint32_t p41 = edx;                                                    /* 0x004894F0 push */
    ecx = esi;                                                             /* 0x004894F1 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x8u);                /* 0x004894F3 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p41), At<const SupplyKindTableEntry>(p40)));  /* 0x004894F8 call */
    eax = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x004894FD mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x004894FF lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(eax);               /* 0x00489503 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x7u);                /* 0x00489507 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048950C call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489511 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x6u);                /* 0x00489515 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048951A call */
    ecx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x0048951F mov */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489523 lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(ecx)->value.priorities);                                                          /* 0x00489527 add */
    uint32_t p42 = edx;                                                    /* 0x0048952A push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p42)));  /* 0x0048952B call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489530 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x00489534 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489538 call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048953D lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x00489541 lea */
    uint32_t p43 = eax;                                                    /* 0x00489545 push */
    uint32_t p44 = ebx;                                                    /* 0x00489546 push */
    uint32_t p45 = ecx;                                                    /* 0x00489547 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489548 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p45), (uint8_t)p44, At<const uint8_t>(p43)));  /* 0x0048954C call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489551 lea */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x00489555 lea */
    uint32_t p46 = edx;                                                    /* 0x00489559 push */
    uint32_t p47 = eax;                                                    /* 0x0048955A push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048955B lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x9u);              /* 0x0048955F mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x00489567 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048956B mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p47), At<const int>(p46)));  /* 0x0048956F call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489574 lea */
    uint32_t p48 = eax;                                                    /* 0x00489578 push */
    uint32_t p49 = ecx;                                                    /* 0x00489579 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048957A lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p49), At<const SupplyKindEntry>(p48)));  /* 0x0048957E call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x00489583 mov */
    edx = GAME_VAR(uint32_t, 0x0077943C);                         /* 0x00489585 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048958B lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x0048958F mov */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489592 lea */
    uint32_t p50 = eax;                                                    /* 0x00489596 push */
    uint32_t p51 = ecx;                                                    /* 0x00489597 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489598 lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x14u);             /* 0x0048959C mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x004895A4 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p51), At<const int>(p50)));  /* 0x004895A8 call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x004895AD lea */
    uint32_t p52 = eax;                                                    /* 0x004895B1 push */
    uint32_t p53 = edx;                                                    /* 0x004895B2 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x004895B3 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p53), At<const SupplyKindEntry>(p52)));  /* 0x004895B7 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x004895BC mov */
    ecx = GAME_VAR(uint32_t, 0x0077955C);                         /* 0x004895BE mov */
    edx = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x004895C4 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x004895C8 mov */
    eax = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x004895CB lea */
    uint32_t p54 = edx;                                                    /* 0x004895CF push */
    uint32_t p55 = eax;                                                    /* 0x004895D0 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x004895D1 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x15u);             /* 0x004895D5 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p55), At<const uint8_t>(p54)));  /* 0x004895DD call */
    ecx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x004895E2 lea */
    uint32_t p56 = eax;                                                    /* 0x004895E6 push */
    uint32_t p57 = ecx;                                                    /* 0x004895E7 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x004895E8 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xAu);                /* 0x004895EC mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p57), At<const CSupplyKindMap>(p56)));  /* 0x004895F1 call */
    edx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x004895F6 lea */
    uint32_t p58 = eax;                                                    /* 0x004895FA push */
    uint32_t p59 = edx;                                                    /* 0x004895FB push */
    ecx = esi;                                                             /* 0x004895FC mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xBu);                /* 0x004895FE mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p59), At<const SupplyKindTableEntry>(p58)));  /* 0x00489603 call */
    eax = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x00489608 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048960A lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(eax);               /* 0x0048960E mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xAu);                /* 0x00489612 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489617 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048961C lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x9u);                /* 0x00489620 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489625 call */
    ecx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x0048962A mov */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048962E lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(ecx)->value.priorities);                                                          /* 0x00489632 add */
    uint32_t p60 = edx;                                                    /* 0x00489635 push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p60)));  /* 0x00489636 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048963B lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048963F mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489643 call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x00489648 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048964C lea */
    uint32_t p61 = eax;                                                    /* 0x00489650 push */
    uint32_t p62 = ebx;                                                    /* 0x00489651 push */
    uint32_t p63 = ecx;                                                    /* 0x00489652 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489653 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p63), (uint8_t)p62, At<const uint8_t>(p61)));  /* 0x00489657 call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048965C lea */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x00489660 lea */
    uint32_t p64 = edx;                                                    /* 0x00489664 push */
    uint32_t p65 = eax;                                                    /* 0x00489665 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489666 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0xCu);              /* 0x0048966A mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x00489672 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x00489676 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p65), At<const int>(p64)));  /* 0x0048967A call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048967F lea */
    uint32_t p66 = eax;                                                    /* 0x00489683 push */
    uint32_t p67 = ecx;                                                    /* 0x00489684 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489685 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p67), At<const SupplyKindEntry>(p66)));  /* 0x00489689 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048968E mov */
    edx = GAME_VAR(uint32_t, 0x00779824);                         /* 0x00489690 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x00489696 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x0048969A mov */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048969D lea */
    uint32_t p68 = eax;                                                    /* 0x004896A1 push */
    uint32_t p69 = ecx;                                                    /* 0x004896A2 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x004896A3 lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x14u);             /* 0x004896A7 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x004896AF mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p69), At<const int>(p68)));  /* 0x004896B3 call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x004896B8 lea */
    uint32_t p70 = eax;                                                    /* 0x004896BC push */
    uint32_t p71 = edx;                                                    /* 0x004896BD push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x004896BE lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p71), At<const SupplyKindEntry>(p70)));  /* 0x004896C2 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x004896C7 mov */
    ecx = GAME_VAR(uint32_t, 0x0077947C);                         /* 0x004896C9 mov */
    edx = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x004896CF lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x004896D3 mov */
    eax = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x004896D6 lea */
    uint32_t p72 = edx;                                                    /* 0x004896DA push */
    uint32_t p73 = eax;                                                    /* 0x004896DB push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x004896DC lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x16u);             /* 0x004896E0 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p73), At<const uint8_t>(p72)));  /* 0x004896E8 call */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xDu);                /* 0x004896ED mov */
    uint32_t p74 = eax;                                                    /* 0x004896F2 push */
    ecx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x004896F3 lea */
    uint32_t p75 = ecx;                                                    /* 0x004896F7 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x004896F8 lea */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p75), At<const CSupplyKindMap>(p74)));  /* 0x004896FC call */
    edx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489701 lea */
    uint32_t p76 = eax;                                                    /* 0x00489705 push */
    uint32_t p77 = edx;                                                    /* 0x00489706 push */
    ecx = esi;                                                             /* 0x00489707 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xEu);                /* 0x00489709 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p77), At<const SupplyKindTableEntry>(p76)));  /* 0x0048970E call */
    eax = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x00489713 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x00489715 lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(eax);               /* 0x00489719 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xDu);                /* 0x0048971D mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489722 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489727 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xCu);                /* 0x0048972B mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489730 call */
    ecx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x00489735 mov */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489739 lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(ecx)->value.priorities);                                                          /* 0x0048973D add */
    uint32_t p78 = edx;                                                    /* 0x00489740 push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p78)));  /* 0x00489741 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489746 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048974A mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048974E call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x00489753 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x00489757 lea */
    uint32_t p79 = eax;                                                    /* 0x0048975B push */
    uint32_t p80 = ebx;                                                    /* 0x0048975C push */
    uint32_t p81 = ecx;                                                    /* 0x0048975D push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048975E lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p81), (uint8_t)p80, At<const uint8_t>(p79)));  /* 0x00489762 call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489767 lea */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048976B lea */
    uint32_t p82 = edx;                                                    /* 0x0048976F push */
    uint32_t p83 = eax;                                                    /* 0x00489770 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489771 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0xFu);              /* 0x00489775 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x24u);             /* 0x0048977D mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x00489785 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p83), At<const int>(p82)));  /* 0x00489789 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048978E lea */
    uint32_t p84 = eax;                                                    /* 0x00489792 push */
    uint32_t p85 = ecx;                                                    /* 0x00489793 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489794 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p85), At<const SupplyKindEntry>(p84)));  /* 0x00489798 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048979D mov */
    edx = GAME_VAR(uint32_t, 0x007794FC);                         /* 0x0048979F mov */
    ecx = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x004897A5 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x004897A9 mov */
    eax = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x004897AC lea */
    uint32_t p86 = eax;                                                    /* 0x004897B0 push */
    uint32_t p87 = ecx;                                                    /* 0x004897B1 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x004897B2 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebp);               /* 0x004897B6 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p87), At<const uint8_t>(p86)));  /* 0x004897BA call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x004897BF lea */
    uint32_t p88 = eax;                                                    /* 0x004897C3 push */
    uint32_t p89 = edx;                                                    /* 0x004897C4 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x004897C5 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x10u);               /* 0x004897C9 mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p89), At<const CSupplyKindMap>(p88)));  /* 0x004897CE call */
    uint32_t p90 = eax;                                                    /* 0x004897D3 push */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x004897D4 lea */
    uint32_t p91 = eax;                                                    /* 0x004897D8 push */
    ecx = esi;                                                             /* 0x004897D9 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x11u);               /* 0x004897DB mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p91), At<const SupplyKindTableEntry>(p90)));  /* 0x004897E0 call */
    ebp = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x004897E5 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x004897E7 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x10u);               /* 0x004897EB mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x004897F0 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x004897F5 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xFu);                /* 0x004897F9 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x004897FE call */
    ecx = AddressOf(&At<SupplyKindTableNode>(ebp)->value.priorities);                              /* 0x00489803 lea */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489806 lea */
    uint32_t p92 = edx;                                                    /* 0x0048980A push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p92)));  /* 0x0048980B call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489810 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x00489814 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489818 call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048981D lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x00489821 lea */
    uint32_t p93 = eax;                                                    /* 0x00489825 push */
    uint32_t p94 = ebx;                                                    /* 0x00489826 push */
    uint32_t p95 = ecx;                                                    /* 0x00489827 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489828 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p95), (uint8_t)p94, At<const uint8_t>(p93)));  /* 0x0048982C call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489831 lea */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x00489835 lea */
    uint32_t p96 = edx;                                                    /* 0x00489839 push */
    uint32_t p97 = eax;                                                    /* 0x0048983A push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048983B lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x12u);             /* 0x0048983F mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x24u);             /* 0x00489847 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048984F mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p97), At<const int>(p96)));  /* 0x00489853 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489858 lea */
    uint32_t p98 = eax;                                                    /* 0x0048985C push */
    uint32_t p99 = ecx;                                                    /* 0x0048985D push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048985E lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p99), At<const SupplyKindEntry>(p98)));  /* 0x00489862 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x00489867 mov */
    edx = GAME_VAR(uint32_t, 0x00779704);                         /* 0x00489869 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048986F lea */
    ebp = 0x10u;                                                           /* 0x00489873 mov */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x00489878 mov */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048987B lea */
    uint32_t p100 = eax;                                                   /* 0x0048987F push */
    uint32_t p101 = ecx;                                                   /* 0x00489880 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489881 lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x00489885 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x00489889 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p101), At<const int>(p100)));  /* 0x0048988D call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489892 lea */
    uint32_t p102 = eax;                                                   /* 0x00489896 push */
    uint32_t p103 = edx;                                                   /* 0x00489897 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489898 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p103), At<const SupplyKindEntry>(p102)));  /* 0x0048989C call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x004898A1 mov */
    ecx = GAME_VAR(uint32_t, 0x0077959C);                         /* 0x004898A3 mov */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x004898A9 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x004898AD mov */
    uint32_t p104 = edx;                                                   /* 0x004898B0 push */
    ecx = esi;                                                             /* 0x004898B1 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0xCu);              /* 0x004898B3 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->At(At<const int>(p104)));  /* 0x004898BB call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x004898C0 lea */
    uint32_t p105 = ecx;                                                   /* 0x004898C4 push */
    ecx = eax;                                                             /* 0x004898C5 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p105)));  /* 0x004898C7 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x004898CC lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x004898D0 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x004898D4 call */
    edx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x004898D9 lea */
    eax = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x004898DD lea */
    uint32_t p106 = edx;                                                   /* 0x004898E1 push */
    uint32_t p107 = ebx;                                                   /* 0x004898E2 push */
    uint32_t p108 = eax;                                                   /* 0x004898E3 push */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x004898E4 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p108), (uint8_t)p107, At<const uint8_t>(p106)));  /* 0x004898E8 call */
    ecx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x004898ED lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x13u);             /* 0x004898F1 mov */
    uint32_t p109 = ecx;                                                   /* 0x004898F9 push */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x004898FA lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x24u);             /* 0x004898FE mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->At(At<const int>(p109)));  /* 0x00489906 call */
    edx = GAME_VAR(uint32_t, 0x0077957C);                         /* 0x0048990B mov */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x00489911 lea */
    *At<int>(eax) = (int)edx;                /* 0x00489915 mov */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489917 lea */
    uint32_t p110 = eax;                                                   /* 0x0048991B push */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebp);               /* 0x0048991C mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->At(At<const int>(p110)));  /* 0x00489920 call */
    ecx = GAME_VAR(uint32_t, 0x0077945C);                         /* 0x00489925 mov */
    edx = (uint32_t)(uintptr_t)(frame + 420);                              /* 0x0048992B lea */
    *At<int>(eax) = (int)ecx;                /* 0x0048992F mov */
    uint32_t p111 = edx;                                                   /* 0x00489931 push */
    ecx = esi;                                                             /* 0x00489932 mov */
    *(uint32_t *)(uintptr_t)(frame + 420) = (uint32_t)(0xDu);              /* 0x00489934 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->At(At<const int>(p111)));  /* 0x0048993C call */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x00489941 lea */
    uint32_t p112 = ecx;                                                   /* 0x00489945 push */
    ecx = eax;                                                             /* 0x00489946 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p112)));  /* 0x00489948 call */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x0048994D lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x00489951 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489955 call */
}

/* 0x489970 Mayans (TribeKind 1) */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitMayans(game::ecosector::CBuildingSupplyPriority *self)
{
    alignas(4) uint8_t frame[0x400];
    uint32_t eax = 0, ebx = 0, ecx = AddressOf(self), edx = 0, esi = 0, edi = 0, ebp = 0;
    esi = ecx;                                                             /* 0x0048998C mov */
    At<CBuildingSupplyPriority>(ecx)->InitCommon();  /* 0x0048998E call */
    eax = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x00489993 lea */
    ebx ^= ebx;                                                            /* 0x00489997 xor */
    uint32_t p1 = eax;                                                     /* 0x00489999 push */
    ecx = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048999A lea */
    uint32_t p2 = ebx;                                                     /* 0x0048999E push */
    uint32_t p3 = ecx;                                                     /* 0x0048999F push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x004899A0 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p3), (uint8_t)p2, At<const uint8_t>(p1)));  /* 0x004899A4 call */
    edx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x004899A9 lea */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x004899AD lea */
    uint32_t p4 = edx;                                                     /* 0x004899B1 push */
    uint32_t p5 = eax;                                                     /* 0x004899B2 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x004899B3 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(ebx);               /* 0x004899B7 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x24u);             /* 0x004899BB mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebx);               /* 0x004899C3 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p5), At<const int>(p4)));  /* 0x004899C7 call */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x004899CC lea */
    uint32_t p6 = eax;                                                     /* 0x004899D0 push */
    uint32_t p7 = ecx;                                                     /* 0x004899D1 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x004899D2 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p7), At<const SupplyKindEntry>(p6)));  /* 0x004899D6 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x004899DB mov */
    edx = GAME_VAR(uint32_t, 0x00779688);                         /* 0x004899DD mov */
    ecx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x004899E3 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x004899E7 mov */
    eax = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x004899EA lea */
    uint32_t p8 = eax;                                                     /* 0x004899EE push */
    uint32_t p9 = ecx;                                                     /* 0x004899EF push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x004899F0 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x27u);             /* 0x004899F4 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p9), At<const uint8_t>(p8)));  /* 0x004899FC call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489A01 lea */
    uint32_t p10 = eax;                                                    /* 0x00489A05 push */
    uint32_t p11 = edx;                                                    /* 0x00489A06 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x00489A07 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x1u);                /* 0x00489A0B mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p11), At<const CSupplyKindMap>(p10)));  /* 0x00489A10 call */
    uint32_t p12 = eax;                                                    /* 0x00489A15 push */
    esi = AddressOf(&At<CBuildingSupplyPriority>(esi)->Table());                                                           /* 0x00489A16 add */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489A19 lea */
    ecx = esi;                                                             /* 0x00489A1D mov */
    uint32_t p13 = eax;                                                    /* 0x00489A1F push */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x2u);                /* 0x00489A20 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p13), At<const SupplyKindTableEntry>(p12)));  /* 0x00489A25 call */
    edi = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x00489A2A mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x00489A2C lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x1u);                /* 0x00489A30 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489A35 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489A3A lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(((uint8_t)ebx));      /* 0x00489A3E mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489A42 call */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489A47 lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(edi)->value.priorities);                              /* 0x00489A4B lea */
    uint32_t p14 = edx;                                                    /* 0x00489A4E push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p14)));  /* 0x00489A4F call */
    edi |= 0xFFFFFFFFu;                                                    /* 0x00489A54 or */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489A57 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x00489A5B mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489A5F call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x00489A64 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x00489A68 lea */
    uint32_t p15 = eax;                                                    /* 0x00489A6C push */
    uint32_t p16 = ebx;                                                    /* 0x00489A6D push */
    uint32_t p17 = ecx;                                                    /* 0x00489A6E push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489A6F lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p17), (uint8_t)p16, At<const uint8_t>(p15)));  /* 0x00489A73 call */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x3u);              /* 0x00489A78 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x14u);             /* 0x00489A80 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x00489A88 mov */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489A8C lea */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x00489A90 lea */
    uint32_t p18 = edx;                                                    /* 0x00489A94 push */
    uint32_t p19 = eax;                                                    /* 0x00489A95 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489A96 lea */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p19), At<const int>(p18)));  /* 0x00489A9A call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489A9F lea */
    uint32_t p20 = eax;                                                    /* 0x00489AA3 push */
    uint32_t p21 = ecx;                                                    /* 0x00489AA4 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489AA5 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p21), At<const SupplyKindEntry>(p20)));  /* 0x00489AA9 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x00489AAE mov */
    edx = GAME_VAR(uint32_t, 0x007794E0);                         /* 0x00489AB0 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x00489AB6 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x00489ABA mov */
    eax = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x00489ABD lea */
    uint32_t p22 = eax;                                                    /* 0x00489AC1 push */
    uint32_t p23 = ecx;                                                    /* 0x00489AC2 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489AC3 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x1Fu);             /* 0x00489AC7 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p23), At<const uint8_t>(p22)));  /* 0x00489ACF call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489AD4 lea */
    uint32_t p24 = eax;                                                    /* 0x00489AD8 push */
    uint32_t p25 = edx;                                                    /* 0x00489AD9 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x00489ADA lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x4u);                /* 0x00489ADE mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p25), At<const CSupplyKindMap>(p24)));  /* 0x00489AE3 call */
    uint32_t p26 = eax;                                                    /* 0x00489AE8 push */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489AE9 lea */
    uint32_t p27 = eax;                                                    /* 0x00489AED push */
    ecx = esi;                                                             /* 0x00489AEE mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x5u);                /* 0x00489AF0 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p27), At<const SupplyKindTableEntry>(p26)));  /* 0x00489AF5 call */
    ebp = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x00489AFA mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x00489AFC lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x4u);                /* 0x00489B00 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489B05 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489B0A lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x3u);                /* 0x00489B0E mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489B13 call */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489B18 lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(ebp)->value.priorities);                              /* 0x00489B1C lea */
    uint32_t p28 = edx;                                                    /* 0x00489B1F push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p28)));  /* 0x00489B20 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489B25 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x00489B29 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489B2D call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x00489B32 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x00489B36 lea */
    uint32_t p29 = eax;                                                    /* 0x00489B3A push */
    uint32_t p30 = ebx;                                                    /* 0x00489B3B push */
    uint32_t p31 = ecx;                                                    /* 0x00489B3C push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489B3D lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p31), (uint8_t)p30, At<const uint8_t>(p29)));  /* 0x00489B41 call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489B46 lea */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x00489B4A lea */
    uint32_t p32 = edx;                                                    /* 0x00489B4E push */
    uint32_t p33 = eax;                                                    /* 0x00489B4F push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489B50 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x6u);              /* 0x00489B54 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x16u);             /* 0x00489B5C mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x00489B64 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p33), At<const int>(p32)));  /* 0x00489B68 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489B6D lea */
    uint32_t p34 = eax;                                                    /* 0x00489B71 push */
    uint32_t p35 = ecx;                                                    /* 0x00489B72 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489B73 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p35), At<const SupplyKindEntry>(p34)));  /* 0x00489B77 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x00489B7C mov */
    edx = GAME_VAR(uint32_t, 0x00779848);                         /* 0x00489B7E mov */
    ecx = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x00489B84 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x00489B88 mov */
    eax = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x00489B8B lea */
    uint32_t p36 = eax;                                                    /* 0x00489B8F push */
    uint32_t p37 = ecx;                                                    /* 0x00489B90 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489B91 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x19u);             /* 0x00489B95 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p37), At<const uint8_t>(p36)));  /* 0x00489B9D call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489BA2 lea */
    uint32_t p38 = eax;                                                    /* 0x00489BA6 push */
    uint32_t p39 = edx;                                                    /* 0x00489BA7 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x00489BA8 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x7u);                /* 0x00489BAC mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p39), At<const CSupplyKindMap>(p38)));  /* 0x00489BB1 call */
    uint32_t p40 = eax;                                                    /* 0x00489BB6 push */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489BB7 lea */
    uint32_t p41 = eax;                                                    /* 0x00489BBB push */
    ecx = esi;                                                             /* 0x00489BBC mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x8u);                /* 0x00489BBE mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p41), At<const SupplyKindTableEntry>(p40)));  /* 0x00489BC3 call */
    ebp = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x00489BC8 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x00489BCA lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x7u);                /* 0x00489BCE mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489BD3 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489BD8 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x6u);                /* 0x00489BDC mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489BE1 call */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489BE6 lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(ebp)->value.priorities);                              /* 0x00489BEA lea */
    uint32_t p42 = edx;                                                    /* 0x00489BED push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p42)));  /* 0x00489BEE call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489BF3 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x00489BF7 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489BFB call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x00489C00 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x00489C04 lea */
    uint32_t p43 = eax;                                                    /* 0x00489C08 push */
    uint32_t p44 = ebx;                                                    /* 0x00489C09 push */
    uint32_t p45 = ecx;                                                    /* 0x00489C0A push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489C0B lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p45), (uint8_t)p44, At<const uint8_t>(p43)));  /* 0x00489C0F call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489C14 lea */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x00489C18 lea */
    uint32_t p46 = edx;                                                    /* 0x00489C1C push */
    uint32_t p47 = eax;                                                    /* 0x00489C1D push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489C1E lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x9u);              /* 0x00489C22 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x16u);             /* 0x00489C2A mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x00489C32 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p47), At<const int>(p46)));  /* 0x00489C36 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489C3B lea */
    uint32_t p48 = eax;                                                    /* 0x00489C3F push */
    uint32_t p49 = ecx;                                                    /* 0x00489C40 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489C41 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p49), At<const SupplyKindEntry>(p48)));  /* 0x00489C45 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x00489C4A mov */
    edx = GAME_VAR(uint32_t, 0x00779768);                         /* 0x00489C4C mov */
    ecx = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x00489C52 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x00489C56 mov */
    eax = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x00489C59 lea */
    uint32_t p50 = eax;                                                    /* 0x00489C5D push */
    uint32_t p51 = ecx;                                                    /* 0x00489C5E push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489C5F lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x3u);              /* 0x00489C63 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p51), At<const uint8_t>(p50)));  /* 0x00489C6B call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489C70 lea */
    uint32_t p52 = eax;                                                    /* 0x00489C74 push */
    uint32_t p53 = edx;                                                    /* 0x00489C75 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x00489C76 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xAu);                /* 0x00489C7A mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p53), At<const CSupplyKindMap>(p52)));  /* 0x00489C7F call */
    uint32_t p54 = eax;                                                    /* 0x00489C84 push */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489C85 lea */
    uint32_t p55 = eax;                                                    /* 0x00489C89 push */
    ecx = esi;                                                             /* 0x00489C8A mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xBu);                /* 0x00489C8C mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p55), At<const SupplyKindTableEntry>(p54)));  /* 0x00489C91 call */
    ebp = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x00489C96 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x00489C98 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xAu);                /* 0x00489C9C mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489CA1 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489CA6 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x9u);                /* 0x00489CAA mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489CAF call */
    ecx = AddressOf(&At<SupplyKindTableNode>(ebp)->value.priorities);                              /* 0x00489CB4 lea */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489CB7 lea */
    uint32_t p56 = edx;                                                    /* 0x00489CBB push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p56)));  /* 0x00489CBC call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489CC1 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x00489CC5 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489CC9 call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x00489CCE lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x00489CD2 lea */
    uint32_t p57 = eax;                                                    /* 0x00489CD6 push */
    uint32_t p58 = ebx;                                                    /* 0x00489CD7 push */
    uint32_t p59 = ecx;                                                    /* 0x00489CD8 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489CD9 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p59), (uint8_t)p58, At<const uint8_t>(p57)));  /* 0x00489CDD call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489CE2 lea */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x00489CE6 lea */
    ebp = 0xAu;                                                            /* 0x00489CEA mov */
    uint32_t p60 = edx;                                                    /* 0x00489CEF push */
    uint32_t p61 = eax;                                                    /* 0x00489CF0 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489CF1 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0xCu);              /* 0x00489CF5 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x00489CFD mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x00489D01 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p61), At<const int>(p60)));  /* 0x00489D05 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489D0A lea */
    uint32_t p62 = eax;                                                    /* 0x00489D0E push */
    uint32_t p63 = ecx;                                                    /* 0x00489D0F push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489D10 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p63), At<const SupplyKindEntry>(p62)));  /* 0x00489D14 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x00489D19 mov */
    edx = GAME_VAR(uint32_t, 0x00779400);                         /* 0x00489D1B mov */
    ecx = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x00489D21 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x00489D25 mov */
    eax = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x00489D28 lea */
    uint32_t p64 = eax;                                                    /* 0x00489D2C push */
    uint32_t p65 = ecx;                                                    /* 0x00489D2D push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489D2E lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x13u);             /* 0x00489D32 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p65), At<const uint8_t>(p64)));  /* 0x00489D3A call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489D3F lea */
    uint32_t p66 = eax;                                                    /* 0x00489D43 push */
    uint32_t p67 = edx;                                                    /* 0x00489D44 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x00489D45 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xDu);                /* 0x00489D49 mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p67), At<const CSupplyKindMap>(p66)));  /* 0x00489D4E call */
    uint32_t p68 = eax;                                                    /* 0x00489D53 push */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489D54 lea */
    uint32_t p69 = eax;                                                    /* 0x00489D58 push */
    ecx = esi;                                                             /* 0x00489D59 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xEu);                /* 0x00489D5B mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p69), At<const SupplyKindTableEntry>(p68)));  /* 0x00489D60 call */
    ecx = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x00489D65 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xDu);                /* 0x00489D67 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ecx);               /* 0x00489D6C mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x00489D70 lea */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489D74 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489D79 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xCu);                /* 0x00489D7D mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489D82 call */
    edx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x00489D87 mov */
    eax = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489D8B lea */
    uint32_t p70 = eax;                                                    /* 0x00489D8F push */
    ecx = AddressOf(&At<SupplyKindTableNode>(edx)->value.priorities);                              /* 0x00489D90 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p70)));  /* 0x00489D93 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489D98 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x00489D9C mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489DA0 call */
    ecx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x00489DA5 lea */
    edx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x00489DA9 lea */
    uint32_t p71 = ecx;                                                    /* 0x00489DAD push */
    uint32_t p72 = ebx;                                                    /* 0x00489DAE push */
    uint32_t p73 = edx;                                                    /* 0x00489DAF push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489DB0 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p73), (uint8_t)p72, At<const uint8_t>(p71)));  /* 0x00489DB4 call */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0xFu);              /* 0x00489DB9 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x00489DC1 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x00489DC5 mov */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489DC9 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x00489DCD lea */
    uint32_t p74 = eax;                                                    /* 0x00489DD1 push */
    uint32_t p75 = ecx;                                                    /* 0x00489DD2 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489DD3 lea */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p75), At<const int>(p74)));  /* 0x00489DD7 call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489DDC lea */
    uint32_t p76 = eax;                                                    /* 0x00489DE0 push */
    uint32_t p77 = edx;                                                    /* 0x00489DE1 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489DE2 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p77), At<const SupplyKindEntry>(p76)));  /* 0x00489DE6 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x00489DEB mov */
    ecx = GAME_VAR(uint32_t, 0x007795E8);                         /* 0x00489DED mov */
    edx = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x00489DF3 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x00489DF7 mov */
    eax = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x00489DFA lea */
    uint32_t p78 = edx;                                                    /* 0x00489DFE push */
    uint32_t p79 = eax;                                                    /* 0x00489DFF push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489E00 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x14u);             /* 0x00489E04 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p79), At<const uint8_t>(p78)));  /* 0x00489E0C call */
    ecx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489E11 lea */
    uint32_t p80 = eax;                                                    /* 0x00489E15 push */
    uint32_t p81 = ecx;                                                    /* 0x00489E16 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x00489E17 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x10u);               /* 0x00489E1B mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p81), At<const CSupplyKindMap>(p80)));  /* 0x00489E20 call */
    edx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489E25 lea */
    uint32_t p82 = eax;                                                    /* 0x00489E29 push */
    uint32_t p83 = edx;                                                    /* 0x00489E2A push */
    ecx = esi;                                                             /* 0x00489E2B mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x11u);               /* 0x00489E2D mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p83), At<const SupplyKindTableEntry>(p82)));  /* 0x00489E32 call */
    eax = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x00489E37 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x00489E39 lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(eax);               /* 0x00489E3D mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x10u);               /* 0x00489E41 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489E46 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489E4B lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xFu);                /* 0x00489E4F mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489E54 call */
    ecx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x00489E59 mov */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489E5D lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(ecx)->value.priorities);                                                          /* 0x00489E61 add */
    uint32_t p84 = edx;                                                    /* 0x00489E64 push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p84)));  /* 0x00489E65 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489E6A lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x00489E6E mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489E72 call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x00489E77 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x00489E7B lea */
    uint32_t p85 = eax;                                                    /* 0x00489E7F push */
    uint32_t p86 = ebx;                                                    /* 0x00489E80 push */
    uint32_t p87 = ecx;                                                    /* 0x00489E81 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489E82 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p87), (uint8_t)p86, At<const uint8_t>(p85)));  /* 0x00489E86 call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489E8B lea */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x00489E8F lea */
    uint32_t p88 = edx;                                                    /* 0x00489E93 push */
    uint32_t p89 = eax;                                                    /* 0x00489E94 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489E95 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x12u);             /* 0x00489E99 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x00489EA1 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x00489EA5 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p89), At<const int>(p88)));  /* 0x00489EA9 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489EAE lea */
    uint32_t p90 = eax;                                                    /* 0x00489EB2 push */
    uint32_t p91 = ecx;                                                    /* 0x00489EB3 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489EB4 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p91), At<const SupplyKindEntry>(p90)));  /* 0x00489EB8 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x00489EBD mov */
    edx = GAME_VAR(uint32_t, 0x00779440);                         /* 0x00489EBF mov */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x00489EC5 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x00489EC9 mov */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489ECC lea */
    uint32_t p92 = eax;                                                    /* 0x00489ED0 push */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x14u);             /* 0x00489ED1 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x00489ED9 mov */
    uint32_t p93 = ecx;                                                    /* 0x00489EDD push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489EDE lea */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p93), At<const int>(p92)));  /* 0x00489EE2 call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489EE7 lea */
    uint32_t p94 = eax;                                                    /* 0x00489EEB push */
    uint32_t p95 = edx;                                                    /* 0x00489EEC push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489EED lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p95), At<const SupplyKindEntry>(p94)));  /* 0x00489EF1 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x00489EF6 mov */
    ecx = GAME_VAR(uint32_t, 0x00779560);                         /* 0x00489EF8 mov */
    edx = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x00489EFE lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x00489F02 mov */
    eax = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x00489F05 lea */
    uint32_t p96 = edx;                                                    /* 0x00489F09 push */
    uint32_t p97 = eax;                                                    /* 0x00489F0A push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489F0B lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x15u);             /* 0x00489F0F mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p97), At<const uint8_t>(p96)));  /* 0x00489F17 call */
    ecx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489F1C lea */
    uint32_t p98 = eax;                                                    /* 0x00489F20 push */
    uint32_t p99 = ecx;                                                    /* 0x00489F21 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x00489F22 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x13u);               /* 0x00489F26 mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p99), At<const CSupplyKindMap>(p98)));  /* 0x00489F2B call */
    edx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489F30 lea */
    uint32_t p100 = eax;                                                   /* 0x00489F34 push */
    uint32_t p101 = edx;                                                   /* 0x00489F35 push */
    ecx = esi;                                                             /* 0x00489F36 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x14u);               /* 0x00489F38 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p101), At<const SupplyKindTableEntry>(p100)));  /* 0x00489F3D call */
    eax = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x00489F42 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x00489F44 lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(eax);               /* 0x00489F48 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x13u);               /* 0x00489F4C mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489F51 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489F56 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x12u);               /* 0x00489F5A mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489F5F call */
    ecx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x00489F64 mov */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489F68 lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(ecx)->value.priorities);                                                          /* 0x00489F6C add */
    uint32_t p102 = edx;                                                   /* 0x00489F6F push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p102)));  /* 0x00489F70 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489F75 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x00489F79 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x00489F7D call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x00489F82 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x00489F86 lea */
    uint32_t p103 = eax;                                                   /* 0x00489F8A push */
    uint32_t p104 = ebx;                                                   /* 0x00489F8B push */
    uint32_t p105 = ecx;                                                   /* 0x00489F8C push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489F8D lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p105), (uint8_t)p104, At<const uint8_t>(p103)));  /* 0x00489F91 call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489F96 lea */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x00489F9A lea */
    uint32_t p106 = edx;                                                   /* 0x00489F9E push */
    uint32_t p107 = eax;                                                   /* 0x00489F9F push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489FA0 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x15u);             /* 0x00489FA4 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x00489FAC mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x00489FB0 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p107), At<const int>(p106)));  /* 0x00489FB4 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489FB9 lea */
    uint32_t p108 = eax;                                                   /* 0x00489FBD push */
    uint32_t p109 = ecx;                                                   /* 0x00489FBE push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489FBF lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p109), At<const SupplyKindEntry>(p108)));  /* 0x00489FC3 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x00489FC8 mov */
    edx = GAME_VAR(uint32_t, 0x00779828);                         /* 0x00489FCA mov */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x00489FD0 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x00489FD4 mov */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x00489FD7 lea */
    uint32_t p110 = eax;                                                   /* 0x00489FDB push */
    uint32_t p111 = ecx;                                                   /* 0x00489FDC push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x00489FDD lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x14u);             /* 0x00489FE1 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x00489FE9 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p111), At<const int>(p110)));  /* 0x00489FED call */
    uint32_t p112 = eax;                                                   /* 0x00489FF2 push */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x00489FF3 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x00489FF7 lea */
    uint32_t p113 = edx;                                                   /* 0x00489FFB push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p113), At<const SupplyKindEntry>(p112)));  /* 0x00489FFC call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048A001 mov */
    ecx = GAME_VAR(uint32_t, 0x00779480);                         /* 0x0048A003 mov */
    edx = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048A009 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x0048A00D mov */
    eax = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048A010 lea */
    uint32_t p114 = edx;                                                   /* 0x0048A014 push */
    uint32_t p115 = eax;                                                   /* 0x0048A015 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A016 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x16u);             /* 0x0048A01A mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p115), At<const uint8_t>(p114)));  /* 0x0048A022 call */
    ecx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A027 lea */
    uint32_t p116 = eax;                                                   /* 0x0048A02B push */
    uint32_t p117 = ecx;                                                   /* 0x0048A02C push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048A02D lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x16u);               /* 0x0048A031 mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p117), At<const CSupplyKindMap>(p116)));  /* 0x0048A036 call */
    edx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A03B lea */
    uint32_t p118 = eax;                                                   /* 0x0048A03F push */
    uint32_t p119 = edx;                                                   /* 0x0048A040 push */
    ecx = esi;                                                             /* 0x0048A041 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x17u);               /* 0x0048A043 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p119), At<const SupplyKindTableEntry>(p118)));  /* 0x0048A048 call */
    eax = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048A04D mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048A04F lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(eax);               /* 0x0048A053 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x16u);               /* 0x0048A057 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A05C call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A061 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x15u);               /* 0x0048A065 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A06A call */
    ecx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x0048A06F mov */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A073 lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(ecx)->value.priorities);                                                          /* 0x0048A077 add */
    uint32_t p120 = edx;                                                   /* 0x0048A07A push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p120)));  /* 0x0048A07B call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A080 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048A084 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A088 call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048A08D lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048A091 lea */
    uint32_t p121 = eax;                                                   /* 0x0048A095 push */
    uint32_t p122 = ebx;                                                   /* 0x0048A096 push */
    uint32_t p123 = ecx;                                                   /* 0x0048A097 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A098 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p123), (uint8_t)p122, At<const uint8_t>(p121)));  /* 0x0048A09C call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A0A1 lea */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048A0A5 lea */
    uint32_t p124 = edx;                                                   /* 0x0048A0A9 push */
    uint32_t p125 = eax;                                                   /* 0x0048A0AA push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A0AB lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x18u);             /* 0x0048A0AF mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x24u);             /* 0x0048A0B7 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048A0BF mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p125), At<const int>(p124)));  /* 0x0048A0C3 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A0C8 lea */
    uint32_t p126 = eax;                                                   /* 0x0048A0CC push */
    uint32_t p127 = ecx;                                                   /* 0x0048A0CD push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A0CE lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p127), At<const SupplyKindEntry>(p126)));  /* 0x0048A0D2 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048A0D7 mov */
    edx = GAME_VAR(uint32_t, 0x00779500);                         /* 0x0048A0D9 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048A0DF lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x0048A0E3 mov */
    eax = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048A0E6 lea */
    uint32_t p128 = eax;                                                   /* 0x0048A0EA push */
    uint32_t p129 = ecx;                                                   /* 0x0048A0EB push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A0EC lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebp);               /* 0x0048A0F0 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p129), At<const uint8_t>(p128)));  /* 0x0048A0F4 call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A0F9 lea */
    uint32_t p130 = eax;                                                   /* 0x0048A0FD push */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x19u);               /* 0x0048A0FE mov */
    uint32_t p131 = edx;                                                   /* 0x0048A103 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048A104 lea */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p131), At<const CSupplyKindMap>(p130)));  /* 0x0048A108 call */
    uint32_t p132 = eax;                                                   /* 0x0048A10D push */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A10E lea */
    uint32_t p133 = eax;                                                   /* 0x0048A112 push */
    ecx = esi;                                                             /* 0x0048A113 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x1Au);               /* 0x0048A115 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p133), At<const SupplyKindTableEntry>(p132)));  /* 0x0048A11A call */
    ebp = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048A11F mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048A121 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x19u);               /* 0x0048A125 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A12A call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A12F lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x18u);               /* 0x0048A133 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A138 call */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A13D lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(ebp)->value.priorities);                              /* 0x0048A141 lea */
    uint32_t p134 = edx;                                                   /* 0x0048A144 push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p134)));  /* 0x0048A145 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A14A lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048A14E mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A152 call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048A157 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048A15B lea */
    uint32_t p135 = eax;                                                   /* 0x0048A15F push */
    uint32_t p136 = ebx;                                                   /* 0x0048A160 push */
    uint32_t p137 = ecx;                                                   /* 0x0048A161 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A162 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p137), (uint8_t)p136, At<const uint8_t>(p135)));  /* 0x0048A166 call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A16B lea */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048A16F lea */
    ebp = 0x24u;                                                           /* 0x0048A173 mov */
    uint32_t p138 = edx;                                                   /* 0x0048A178 push */
    uint32_t p139 = eax;                                                   /* 0x0048A179 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A17A lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x1Bu);             /* 0x0048A17E mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x0048A186 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048A18A mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p139), At<const int>(p138)));  /* 0x0048A18E call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A193 lea */
    uint32_t p140 = eax;                                                   /* 0x0048A197 push */
    uint32_t p141 = ecx;                                                   /* 0x0048A198 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A199 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p141), At<const SupplyKindEntry>(p140)));  /* 0x0048A19D call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048A1A2 mov */
    edx = GAME_VAR(uint32_t, 0x00779708);                         /* 0x0048A1A4 mov */
    ebx = 0x10u;                                                           /* 0x0048A1AA mov */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A1AF lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x0048A1B3 mov */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A1B6 lea */
    uint32_t p142 = eax;                                                   /* 0x0048A1BA push */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048A1BB mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->At(At<const int>(p142)));  /* 0x0048A1BF call */
    ecx = GAME_VAR(uint32_t, 0x007795A0);                         /* 0x0048A1C4 mov */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A1CA lea */
    *At<int>(eax) = (int)ecx;                /* 0x0048A1CE mov */
    uint32_t p143 = edx;                                                   /* 0x0048A1D0 push */
    ecx = esi;                                                             /* 0x0048A1D1 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0xCu);              /* 0x0048A1D3 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->At(At<const int>(p143)));  /* 0x0048A1DB call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A1E0 lea */
    uint32_t p144 = ecx;                                                   /* 0x0048A1E4 push */
    ecx = eax;                                                             /* 0x0048A1E5 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p144)));  /* 0x0048A1E7 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A1EC lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048A1F0 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A1F4 call */
    edx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048A1F9 lea */
    eax = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048A1FD lea */
    uint32_t p145 = edx;                                                   /* 0x0048A201 push */
    uint32_t p146 = eax;                                                   /* 0x0048A202 push */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x0048A203 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p146), At<const uint8_t>(p145)));  /* 0x0048A207 call */
    ecx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A20C lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x1Cu);             /* 0x0048A210 mov */
    uint32_t p147 = ecx;                                                   /* 0x0048A218 push */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebp);               /* 0x0048A219 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x0048A21D lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->At(At<const int>(p147)));  /* 0x0048A221 call */
    edx = GAME_VAR(uint32_t, 0x00779580);                         /* 0x0048A226 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x0048A22C lea */
    *At<int>(eax) = (int)edx;                /* 0x0048A230 mov */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A232 lea */
    uint32_t p148 = eax;                                                   /* 0x0048A236 push */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048A237 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->At(At<const int>(p148)));  /* 0x0048A23B call */
    ecx = GAME_VAR(uint32_t, 0x00779460);                         /* 0x0048A240 mov */
    edx = (uint32_t)(uintptr_t)(frame + 420);                              /* 0x0048A246 lea */
    *At<int>(eax) = (int)ecx;                /* 0x0048A24A mov */
    uint32_t p149 = edx;                                                   /* 0x0048A24C push */
    ecx = esi;                                                             /* 0x0048A24D mov */
    *(uint32_t *)(uintptr_t)(frame + 420) = (uint32_t)(0xDu);              /* 0x0048A24F mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->At(At<const int>(p149)));  /* 0x0048A257 call */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x0048A25C lea */
    uint32_t p150 = ecx;                                                   /* 0x0048A260 push */
    ecx = eax;                                                             /* 0x0048A261 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p150)));  /* 0x0048A263 call */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x0048A268 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048A26C mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A270 call */
}

/* 0x48A290 Vikings (TribeKind 2) */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitVikings(game::ecosector::CBuildingSupplyPriority *self)
{
    alignas(4) uint8_t frame[0x400];
    uint32_t eax = 0, ebx = 0, ecx = AddressOf(self), edx = 0, esi = 0, edi = 0, ebp = 0;
    esi = ecx;                                                             /* 0x0048A2AC mov */
    At<CBuildingSupplyPriority>(ecx)->InitCommon();  /* 0x0048A2AE call */
    eax = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048A2B3 lea */
    ebx ^= ebx;                                                            /* 0x0048A2B7 xor */
    uint32_t p1 = eax;                                                     /* 0x0048A2B9 push */
    ecx = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048A2BA lea */
    uint32_t p2 = ebx;                                                     /* 0x0048A2BE push */
    uint32_t p3 = ecx;                                                     /* 0x0048A2BF push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A2C0 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p3), (uint8_t)p2, At<const uint8_t>(p1)));  /* 0x0048A2C4 call */
    edx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048A2C9 lea */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A2CD lea */
    ebp = 0xAu;                                                            /* 0x0048A2D1 mov */
    uint32_t p4 = edx;                                                     /* 0x0048A2D6 push */
    uint32_t p5 = eax;                                                     /* 0x0048A2D7 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A2D8 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(ebx);               /* 0x0048A2DC mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebp);               /* 0x0048A2E0 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebx);               /* 0x0048A2E4 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p5), At<const int>(p4)));  /* 0x0048A2E8 call */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A2ED lea */
    uint32_t p6 = eax;                                                     /* 0x0048A2F1 push */
    uint32_t p7 = ecx;                                                     /* 0x0048A2F2 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A2F3 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p7), At<const SupplyKindEntry>(p6)));  /* 0x0048A2F7 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048A2FC mov */
    edx = GAME_VAR(uint32_t, 0x007797CC);                         /* 0x0048A2FE mov */
    ecx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048A304 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x0048A308 mov */
    eax = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048A30B lea */
    uint32_t p8 = eax;                                                     /* 0x0048A30F push */
    uint32_t p9 = ecx;                                                     /* 0x0048A310 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A311 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x1Cu);             /* 0x0048A315 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p9), At<const uint8_t>(p8)));  /* 0x0048A31D call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A322 lea */
    uint32_t p10 = eax;                                                    /* 0x0048A326 push */
    uint32_t p11 = edx;                                                    /* 0x0048A327 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048A328 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x1u);                /* 0x0048A32C mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p11), At<const CSupplyKindMap>(p10)));  /* 0x0048A331 call */
    uint32_t p12 = eax;                                                    /* 0x0048A336 push */
    esi = AddressOf(&At<CBuildingSupplyPriority>(esi)->Table());                                                           /* 0x0048A337 add */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A33A lea */
    ecx = esi;                                                             /* 0x0048A33E mov */
    uint32_t p13 = eax;                                                    /* 0x0048A340 push */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x2u);                /* 0x0048A341 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p13), At<const SupplyKindTableEntry>(p12)));  /* 0x0048A346 call */
    edi = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048A34B mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048A34D lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x1u);                /* 0x0048A351 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A356 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A35B lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(((uint8_t)ebx));      /* 0x0048A35F mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A363 call */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A368 lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(edi)->value.priorities);                              /* 0x0048A36C lea */
    uint32_t p14 = edx;                                                    /* 0x0048A36F push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p14)));  /* 0x0048A370 call */
    edi |= 0xFFFFFFFFu;                                                    /* 0x0048A375 or */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A378 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048A37C mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A380 call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048A385 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048A389 lea */
    uint32_t p15 = eax;                                                    /* 0x0048A38D push */
    uint32_t p16 = ebx;                                                    /* 0x0048A38E push */
    uint32_t p17 = ecx;                                                    /* 0x0048A38F push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A390 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p17), (uint8_t)p16, At<const uint8_t>(p15)));  /* 0x0048A394 call */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x3u);              /* 0x0048A399 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x14u);             /* 0x0048A3A1 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048A3A9 mov */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A3AD lea */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048A3B1 lea */
    uint32_t p18 = edx;                                                    /* 0x0048A3B5 push */
    uint32_t p19 = eax;                                                    /* 0x0048A3B6 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A3B7 lea */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p19), At<const int>(p18)));  /* 0x0048A3BB call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A3C0 lea */
    uint32_t p20 = eax;                                                    /* 0x0048A3C4 push */
    uint32_t p21 = ecx;                                                    /* 0x0048A3C5 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A3C6 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p21), At<const SupplyKindEntry>(p20)));  /* 0x0048A3CA call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048A3CF mov */
    edx = GAME_VAR(uint32_t, 0x007794E4);                         /* 0x0048A3D1 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048A3D7 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x0048A3DB mov */
    eax = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048A3DE lea */
    uint32_t p22 = eax;                                                    /* 0x0048A3E2 push */
    uint32_t p23 = ecx;                                                    /* 0x0048A3E3 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A3E4 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x1Fu);             /* 0x0048A3E8 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p23), At<const uint8_t>(p22)));  /* 0x0048A3F0 call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A3F5 lea */
    uint32_t p24 = eax;                                                    /* 0x0048A3F9 push */
    uint32_t p25 = edx;                                                    /* 0x0048A3FA push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048A3FB lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x4u);                /* 0x0048A3FF mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p25), At<const CSupplyKindMap>(p24)));  /* 0x0048A404 call */
    uint32_t p26 = eax;                                                    /* 0x0048A409 push */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A40A lea */
    uint32_t p27 = eax;                                                    /* 0x0048A40E push */
    ecx = esi;                                                             /* 0x0048A40F mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x5u);                /* 0x0048A411 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p27), At<const SupplyKindTableEntry>(p26)));  /* 0x0048A416 call */
    ecx = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048A41B mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x4u);                /* 0x0048A41D mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ecx);               /* 0x0048A422 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048A426 lea */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A42A call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A42F lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x3u);                /* 0x0048A433 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A438 call */
    edx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x0048A43D mov */
    eax = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A441 lea */
    uint32_t p28 = eax;                                                    /* 0x0048A445 push */
    ecx = AddressOf(&At<SupplyKindTableNode>(edx)->value.priorities);                              /* 0x0048A446 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p28)));  /* 0x0048A449 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A44E lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048A452 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A456 call */
    ecx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048A45B lea */
    edx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048A45F lea */
    uint32_t p29 = ecx;                                                    /* 0x0048A463 push */
    uint32_t p30 = ebx;                                                    /* 0x0048A464 push */
    uint32_t p31 = edx;                                                    /* 0x0048A465 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A466 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p31), (uint8_t)p30, At<const uint8_t>(p29)));  /* 0x0048A46A call */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A46F lea */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048A473 lea */
    uint32_t p32 = eax;                                                    /* 0x0048A477 push */
    uint32_t p33 = ecx;                                                    /* 0x0048A478 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A479 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x6u);              /* 0x0048A47D mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x0048A485 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048A489 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p33), At<const int>(p32)));  /* 0x0048A48D call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A492 lea */
    uint32_t p34 = eax;                                                    /* 0x0048A496 push */
    uint32_t p35 = edx;                                                    /* 0x0048A497 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A498 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p35), At<const SupplyKindEntry>(p34)));  /* 0x0048A49C call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048A4A1 mov */
    ecx = GAME_VAR(uint32_t, 0x00779404);                         /* 0x0048A4A3 mov */
    edx = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048A4A9 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x0048A4AD mov */
    eax = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048A4B0 lea */
    uint32_t p36 = edx;                                                    /* 0x0048A4B4 push */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x13u);             /* 0x0048A4B5 mov */
    uint32_t p37 = eax;                                                    /* 0x0048A4BD push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A4BE lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p37), At<const uint8_t>(p36)));  /* 0x0048A4C2 call */
    ecx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A4C7 lea */
    uint32_t p38 = eax;                                                    /* 0x0048A4CB push */
    uint32_t p39 = ecx;                                                    /* 0x0048A4CC push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048A4CD lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x7u);                /* 0x0048A4D1 mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p39), At<const CSupplyKindMap>(p38)));  /* 0x0048A4D6 call */
    edx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A4DB lea */
    uint32_t p40 = eax;                                                    /* 0x0048A4DF push */
    uint32_t p41 = edx;                                                    /* 0x0048A4E0 push */
    ecx = esi;                                                             /* 0x0048A4E1 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x8u);                /* 0x0048A4E3 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p41), At<const SupplyKindTableEntry>(p40)));  /* 0x0048A4E8 call */
    eax = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048A4ED mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048A4EF lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(eax);               /* 0x0048A4F3 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x7u);                /* 0x0048A4F7 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A4FC call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A501 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x6u);                /* 0x0048A505 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A50A call */
    ecx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x0048A50F mov */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A513 lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(ecx)->value.priorities);                                                          /* 0x0048A517 add */
    uint32_t p42 = edx;                                                    /* 0x0048A51A push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p42)));  /* 0x0048A51B call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A520 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048A524 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A528 call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048A52D lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048A531 lea */
    uint32_t p43 = eax;                                                    /* 0x0048A535 push */
    uint32_t p44 = ebx;                                                    /* 0x0048A536 push */
    uint32_t p45 = ecx;                                                    /* 0x0048A537 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A538 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p45), (uint8_t)p44, At<const uint8_t>(p43)));  /* 0x0048A53C call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A541 lea */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048A545 lea */
    uint32_t p46 = edx;                                                    /* 0x0048A549 push */
    uint32_t p47 = eax;                                                    /* 0x0048A54A push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A54B lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x9u);              /* 0x0048A54F mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x0048A557 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048A55B mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p47), At<const int>(p46)));  /* 0x0048A55F call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A564 lea */
    uint32_t p48 = eax;                                                    /* 0x0048A568 push */
    uint32_t p49 = ecx;                                                    /* 0x0048A569 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A56A lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p49), At<const SupplyKindEntry>(p48)));  /* 0x0048A56E call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048A573 mov */
    edx = GAME_VAR(uint32_t, 0x007795EC);                         /* 0x0048A575 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048A57B lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x0048A57F mov */
    eax = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048A582 lea */
    uint32_t p50 = eax;                                                    /* 0x0048A586 push */
    uint32_t p51 = ecx;                                                    /* 0x0048A587 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A588 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x14u);             /* 0x0048A58C mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p51), At<const uint8_t>(p50)));  /* 0x0048A594 call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A599 lea */
    uint32_t p52 = eax;                                                    /* 0x0048A59D push */
    uint32_t p53 = edx;                                                    /* 0x0048A59E push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048A59F lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xAu);                /* 0x0048A5A3 mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p53), At<const CSupplyKindMap>(p52)));  /* 0x0048A5A8 call */
    uint32_t p54 = eax;                                                    /* 0x0048A5AD push */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A5AE lea */
    uint32_t p55 = eax;                                                    /* 0x0048A5B2 push */
    ecx = esi;                                                             /* 0x0048A5B3 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xBu);                /* 0x0048A5B5 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p55), At<const SupplyKindTableEntry>(p54)));  /* 0x0048A5BA call */
    ecx = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048A5BF mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xAu);                /* 0x0048A5C1 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ecx);               /* 0x0048A5C6 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048A5CA lea */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A5CE call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A5D3 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x9u);                /* 0x0048A5D7 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A5DC call */
    edx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x0048A5E1 mov */
    eax = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A5E5 lea */
    uint32_t p56 = eax;                                                    /* 0x0048A5E9 push */
    ecx = AddressOf(&At<SupplyKindTableNode>(edx)->value.priorities);                              /* 0x0048A5EA lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p56)));  /* 0x0048A5ED call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A5F2 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048A5F6 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A5FA call */
    ecx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048A5FF lea */
    edx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048A603 lea */
    uint32_t p57 = ecx;                                                    /* 0x0048A607 push */
    uint32_t p58 = ebx;                                                    /* 0x0048A608 push */
    uint32_t p59 = edx;                                                    /* 0x0048A609 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A60A lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p59), (uint8_t)p58, At<const uint8_t>(p57)));  /* 0x0048A60E call */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A613 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048A617 lea */
    uint32_t p60 = eax;                                                    /* 0x0048A61B push */
    uint32_t p61 = ecx;                                                    /* 0x0048A61C push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A61D lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0xCu);              /* 0x0048A621 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x0048A629 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048A62D mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p61), At<const int>(p60)));  /* 0x0048A631 call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A636 lea */
    uint32_t p62 = eax;                                                    /* 0x0048A63A push */
    uint32_t p63 = edx;                                                    /* 0x0048A63B push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A63C lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p63), At<const SupplyKindEntry>(p62)));  /* 0x0048A640 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048A645 mov */
    ecx = GAME_VAR(uint32_t, 0x00779444);                         /* 0x0048A647 mov */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A64D lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x0048A651 mov */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048A654 lea */
    uint32_t p64 = edx;                                                    /* 0x0048A658 push */
    uint32_t p65 = eax;                                                    /* 0x0048A659 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A65A lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x14u);             /* 0x0048A65E mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048A666 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p65), At<const int>(p64)));  /* 0x0048A66A call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A66F lea */
    uint32_t p66 = eax;                                                    /* 0x0048A673 push */
    uint32_t p67 = ecx;                                                    /* 0x0048A674 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A675 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p67), At<const SupplyKindEntry>(p66)));  /* 0x0048A679 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048A67E mov */
    edx = GAME_VAR(uint32_t, 0x00779564);                         /* 0x0048A680 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048A686 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x0048A68A mov */
    eax = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048A68D lea */
    uint32_t p68 = eax;                                                    /* 0x0048A691 push */
    uint32_t p69 = ecx;                                                    /* 0x0048A692 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A693 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x15u);             /* 0x0048A697 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p69), At<const uint8_t>(p68)));  /* 0x0048A69F call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A6A4 lea */
    uint32_t p70 = eax;                                                    /* 0x0048A6A8 push */
    uint32_t p71 = edx;                                                    /* 0x0048A6A9 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048A6AA lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xDu);                /* 0x0048A6AE mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p71), At<const CSupplyKindMap>(p70)));  /* 0x0048A6B3 call */
    uint32_t p72 = eax;                                                    /* 0x0048A6B8 push */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A6B9 lea */
    uint32_t p73 = eax;                                                    /* 0x0048A6BD push */
    ecx = esi;                                                             /* 0x0048A6BE mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xEu);                /* 0x0048A6C0 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p73), At<const SupplyKindTableEntry>(p72)));  /* 0x0048A6C5 call */
    ecx = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048A6CA mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xDu);                /* 0x0048A6CC mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ecx);               /* 0x0048A6D1 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048A6D5 lea */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A6D9 call */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xCu);                /* 0x0048A6DE mov */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A6E3 lea */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A6E7 call */
    edx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x0048A6EC mov */
    eax = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A6F0 lea */
    uint32_t p74 = eax;                                                    /* 0x0048A6F4 push */
    ecx = AddressOf(&At<SupplyKindTableNode>(edx)->value.priorities);                              /* 0x0048A6F5 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p74)));  /* 0x0048A6F8 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A6FD lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048A701 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A705 call */
    ecx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048A70A lea */
    edx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048A70E lea */
    uint32_t p75 = ecx;                                                    /* 0x0048A712 push */
    uint32_t p76 = ebx;                                                    /* 0x0048A713 push */
    uint32_t p77 = edx;                                                    /* 0x0048A714 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A715 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p77), (uint8_t)p76, At<const uint8_t>(p75)));  /* 0x0048A719 call */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A71E lea */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048A722 lea */
    uint32_t p78 = eax;                                                    /* 0x0048A726 push */
    uint32_t p79 = ecx;                                                    /* 0x0048A727 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A728 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0xFu);              /* 0x0048A72C mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x0048A734 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048A738 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p79), At<const int>(p78)));  /* 0x0048A73C call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A741 lea */
    uint32_t p80 = eax;                                                    /* 0x0048A745 push */
    uint32_t p81 = edx;                                                    /* 0x0048A746 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A747 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p81), At<const SupplyKindEntry>(p80)));  /* 0x0048A74B call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048A750 mov */
    ecx = GAME_VAR(uint32_t, 0x0077982C);                         /* 0x0048A752 mov */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A758 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x0048A75C mov */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048A75F lea */
    uint32_t p82 = edx;                                                    /* 0x0048A763 push */
    uint32_t p83 = eax;                                                    /* 0x0048A764 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A765 lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x14u);             /* 0x0048A769 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048A771 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p83), At<const int>(p82)));  /* 0x0048A775 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A77A lea */
    uint32_t p84 = eax;                                                    /* 0x0048A77E push */
    uint32_t p85 = ecx;                                                    /* 0x0048A77F push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A780 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p85), At<const SupplyKindEntry>(p84)));  /* 0x0048A784 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048A789 mov */
    edx = GAME_VAR(uint32_t, 0x00779484);                         /* 0x0048A78B mov */
    ecx = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048A791 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x0048A795 mov */
    eax = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048A798 lea */
    uint32_t p86 = eax;                                                    /* 0x0048A79C push */
    uint32_t p87 = ecx;                                                    /* 0x0048A79D push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A79E lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x16u);             /* 0x0048A7A2 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p87), At<const uint8_t>(p86)));  /* 0x0048A7AA call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A7AF lea */
    uint32_t p88 = eax;                                                    /* 0x0048A7B3 push */
    uint32_t p89 = edx;                                                    /* 0x0048A7B4 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048A7B5 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x10u);               /* 0x0048A7B9 mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p89), At<const CSupplyKindMap>(p88)));  /* 0x0048A7BE call */
    uint32_t p90 = eax;                                                    /* 0x0048A7C3 push */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A7C4 lea */
    uint32_t p91 = eax;                                                    /* 0x0048A7C8 push */
    ecx = esi;                                                             /* 0x0048A7C9 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x11u);               /* 0x0048A7CB mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p91), At<const SupplyKindTableEntry>(p90)));  /* 0x0048A7D0 call */
    ecx = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048A7D5 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x10u);               /* 0x0048A7D7 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ecx);               /* 0x0048A7DC mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048A7E0 lea */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A7E4 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A7E9 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xFu);                /* 0x0048A7ED mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A7F2 call */
    edx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x0048A7F7 mov */
    eax = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A7FB lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(edx)->value.priorities);                              /* 0x0048A7FF lea */
    uint32_t p92 = eax;                                                    /* 0x0048A802 push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p92)));  /* 0x0048A803 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A808 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048A80C mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A810 call */
    ecx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048A815 lea */
    edx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048A819 lea */
    uint32_t p93 = ecx;                                                    /* 0x0048A81D push */
    uint32_t p94 = ebx;                                                    /* 0x0048A81E push */
    uint32_t p95 = edx;                                                    /* 0x0048A81F push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A820 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p95), (uint8_t)p94, At<const uint8_t>(p93)));  /* 0x0048A824 call */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A829 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048A82D lea */
    uint32_t p96 = eax;                                                    /* 0x0048A831 push */
    uint32_t p97 = ecx;                                                    /* 0x0048A832 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A833 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x12u);             /* 0x0048A837 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x24u);             /* 0x0048A83F mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048A847 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p97), At<const int>(p96)));  /* 0x0048A84B call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A850 lea */
    uint32_t p98 = eax;                                                    /* 0x0048A854 push */
    uint32_t p99 = edx;                                                    /* 0x0048A855 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A856 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p99), At<const SupplyKindEntry>(p98)));  /* 0x0048A85A call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048A85F mov */
    ecx = GAME_VAR(uint32_t, 0x00779504);                         /* 0x0048A861 mov */
    edx = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048A867 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x0048A86B mov */
    eax = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048A86E lea */
    uint32_t p100 = edx;                                                   /* 0x0048A872 push */
    uint32_t p101 = eax;                                                   /* 0x0048A873 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A874 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebp);               /* 0x0048A878 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p101), At<const uint8_t>(p100)));  /* 0x0048A87C call */
    ecx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A881 lea */
    uint32_t p102 = eax;                                                   /* 0x0048A885 push */
    uint32_t p103 = ecx;                                                   /* 0x0048A886 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048A887 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x13u);               /* 0x0048A88B mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p103), At<const CSupplyKindMap>(p102)));  /* 0x0048A890 call */
    edx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A895 lea */
    uint32_t p104 = eax;                                                   /* 0x0048A899 push */
    uint32_t p105 = edx;                                                   /* 0x0048A89A push */
    ecx = esi;                                                             /* 0x0048A89B mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x14u);               /* 0x0048A89D mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p105), At<const SupplyKindTableEntry>(p104)));  /* 0x0048A8A2 call */
    ebp = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048A8A7 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048A8A9 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x13u);               /* 0x0048A8AD mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A8B2 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A8B7 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x12u);               /* 0x0048A8BB mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A8C0 call */
    eax = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A8C5 lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(ebp)->value.priorities);                              /* 0x0048A8C9 lea */
    uint32_t p106 = eax;                                                   /* 0x0048A8CC push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p106)));  /* 0x0048A8CD call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A8D2 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048A8D6 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A8DA call */
    ecx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048A8DF lea */
    edx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048A8E3 lea */
    uint32_t p107 = ecx;                                                   /* 0x0048A8E7 push */
    uint32_t p108 = ebx;                                                   /* 0x0048A8E8 push */
    uint32_t p109 = edx;                                                   /* 0x0048A8E9 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A8EA lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p109), (uint8_t)p108, At<const uint8_t>(p107)));  /* 0x0048A8EE call */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A8F3 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x15u);             /* 0x0048A8F7 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x24u);             /* 0x0048A8FF mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048A907 mov */
    uint32_t p110 = eax;                                                   /* 0x0048A90B push */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048A90C lea */
    uint32_t p111 = ecx;                                                   /* 0x0048A910 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A911 lea */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p111), At<const int>(p110)));  /* 0x0048A915 call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A91A lea */
    uint32_t p112 = eax;                                                   /* 0x0048A91E push */
    uint32_t p113 = edx;                                                   /* 0x0048A91F push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A920 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p113), At<const SupplyKindEntry>(p112)));  /* 0x0048A924 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048A929 mov */
    ecx = GAME_VAR(uint32_t, 0x0077970C);                         /* 0x0048A92B mov */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A931 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x0048A935 mov */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048A938 lea */
    uint32_t p114 = edx;                                                   /* 0x0048A93C push */
    uint32_t p115 = eax;                                                   /* 0x0048A93D push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A93E lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x10u);             /* 0x0048A942 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048A94A mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p115), At<const int>(p114)));  /* 0x0048A94E call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A953 lea */
    uint32_t p116 = eax;                                                   /* 0x0048A957 push */
    uint32_t p117 = ecx;                                                   /* 0x0048A958 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A959 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p117), At<const SupplyKindEntry>(p116)));  /* 0x0048A95D call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048A962 mov */
    edx = GAME_VAR(uint32_t, 0x007795A4);                         /* 0x0048A964 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048A96A lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x0048A96E mov */
    eax = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048A971 lea */
    uint32_t p118 = eax;                                                   /* 0x0048A975 push */
    uint32_t p119 = ecx;                                                   /* 0x0048A976 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A977 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0xCu);              /* 0x0048A97B mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p119), At<const uint8_t>(p118)));  /* 0x0048A983 call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A988 lea */
    uint32_t p120 = eax;                                                   /* 0x0048A98C push */
    uint32_t p121 = edx;                                                   /* 0x0048A98D push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048A98E lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x16u);               /* 0x0048A992 mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p121), At<const CSupplyKindMap>(p120)));  /* 0x0048A997 call */
    uint32_t p122 = eax;                                                   /* 0x0048A99C push */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048A99D lea */
    uint32_t p123 = eax;                                                   /* 0x0048A9A1 push */
    ecx = esi;                                                             /* 0x0048A9A2 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x17u);               /* 0x0048A9A4 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p123), At<const SupplyKindTableEntry>(p122)));  /* 0x0048A9A9 call */
    ebp = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048A9AE mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048A9B0 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x16u);               /* 0x0048A9B4 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A9B9 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048A9BE lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x15u);               /* 0x0048A9C2 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A9C7 call */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A9CC lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(ebp)->value.priorities);                              /* 0x0048A9D0 lea */
    uint32_t p124 = edx;                                                   /* 0x0048A9D3 push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p124)));  /* 0x0048A9D4 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A9D9 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048A9DD mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048A9E1 call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048A9E6 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048A9EA lea */
    uint32_t p125 = eax;                                                   /* 0x0048A9EE push */
    uint32_t p126 = ebx;                                                   /* 0x0048A9EF push */
    uint32_t p127 = ecx;                                                   /* 0x0048A9F0 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048A9F1 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p127), (uint8_t)p126, At<const uint8_t>(p125)));  /* 0x0048A9F5 call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048A9FA lea */
    ebx = 0x24u;                                                           /* 0x0048A9FE mov */
    uint32_t p128 = edx;                                                   /* 0x0048AA03 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AA04 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x18u);             /* 0x0048AA08 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048AA10 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->At(At<const int>(p128)));  /* 0x0048AA14 call */
    ecx = GAME_VAR(uint32_t, 0x00779584);                         /* 0x0048AA19 mov */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048AA1F lea */
    *At<int>(eax) = (int)ecx;                /* 0x0048AA23 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x10u);             /* 0x0048AA25 mov */
    uint32_t p129 = edx;                                                   /* 0x0048AA2D push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AA2E lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->At(At<const int>(p129)));  /* 0x0048AA32 call */
    ecx = GAME_VAR(uint32_t, 0x00779464);                         /* 0x0048AA37 mov */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048AA3D lea */
    *At<int>(eax) = (int)ecx;                /* 0x0048AA41 mov */
    uint32_t p130 = edx;                                                   /* 0x0048AA43 push */
    ecx = esi;                                                             /* 0x0048AA44 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0xDu);              /* 0x0048AA46 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->At(At<const int>(p130)));  /* 0x0048AA4E call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AA53 lea */
    uint32_t p131 = ecx;                                                   /* 0x0048AA57 push */
    ecx = eax;                                                             /* 0x0048AA58 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p131)));  /* 0x0048AA5A call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AA5F lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048AA63 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048AA67 call */
    edx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048AA6C lea */
    eax = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048AA70 lea */
    uint32_t p132 = edx;                                                   /* 0x0048AA74 push */
    uint32_t p133 = eax;                                                   /* 0x0048AA75 push */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x0048AA76 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p133), At<const uint8_t>(p132)));  /* 0x0048AA7A call */
    ecx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048AA7F lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x19u);             /* 0x0048AA83 mov */
    uint32_t p134 = ecx;                                                   /* 0x0048AA8B push */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x0048AA8C lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048AA90 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->At(At<const int>(p134)));  /* 0x0048AA94 call */
    edx = GAME_VAR(uint32_t, 0x00779524);                         /* 0x0048AA99 mov */
    ecx = esi;                                                             /* 0x0048AA9F mov */
    *At<int>(eax) = (int)edx;                /* 0x0048AAA1 mov */
    eax = (uint32_t)(uintptr_t)(frame + 420);                              /* 0x0048AAA3 lea */
    uint32_t p135 = eax;                                                   /* 0x0048AAA7 push */
    *(uint32_t *)(uintptr_t)(frame + 420) = (uint32_t)(0x25u);             /* 0x0048AAA8 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->At(At<const int>(p135)));  /* 0x0048AAB0 call */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x0048AAB5 lea */
    uint32_t p136 = ecx;                                                   /* 0x0048AAB9 push */
    ecx = eax;                                                             /* 0x0048AABA mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p136)));  /* 0x0048AABC call */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x0048AAC1 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048AAC5 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048AAC9 call */
}

/* 0x48AAF0 Trojans (TribeKind 4; DarkTribe, TribeKind 3, has no initializer) */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitTrojans(game::ecosector::CBuildingSupplyPriority *self)
{
    alignas(4) uint8_t frame[0x400];
    uint32_t eax = 0, ebx = 0, ecx = AddressOf(self), edx = 0, esi = 0, edi = 0, ebp = 0;
    esi = ecx;                                                             /* 0x0048AB0C mov */
    At<CBuildingSupplyPriority>(ecx)->InitCommon();  /* 0x0048AB0E call */
    eax = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048AB13 lea */
    ebx ^= ebx;                                                            /* 0x0048AB17 xor */
    uint32_t p1 = eax;                                                     /* 0x0048AB19 push */
    ecx = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048AB1A lea */
    uint32_t p2 = ebx;                                                     /* 0x0048AB1E push */
    uint32_t p3 = ecx;                                                     /* 0x0048AB1F push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AB20 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p3), (uint8_t)p2, At<const uint8_t>(p1)));  /* 0x0048AB24 call */
    edx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048AB29 lea */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048AB2D lea */
    uint32_t p4 = edx;                                                     /* 0x0048AB31 push */
    uint32_t p5 = eax;                                                     /* 0x0048AB32 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048AB33 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(ebx);               /* 0x0048AB37 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x16u);             /* 0x0048AB3B mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebx);               /* 0x0048AB43 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p5), At<const int>(p4)));  /* 0x0048AB47 call */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048AB4C lea */
    uint32_t p6 = eax;                                                     /* 0x0048AB50 push */
    uint32_t p7 = ecx;                                                     /* 0x0048AB51 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AB52 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p7), At<const SupplyKindEntry>(p6)));  /* 0x0048AB56 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048AB5B mov */
    edx = GAME_VAR(uint32_t, 0x0077942C);                         /* 0x0048AB5D mov */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048AB63 lea */
    ebp = 0xAu;                                                            /* 0x0048AB67 mov */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x0048AB6C mov */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048AB6F lea */
    uint32_t p8 = eax;                                                     /* 0x0048AB73 push */
    uint32_t p9 = ecx;                                                     /* 0x0048AB74 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048AB75 lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x0048AB79 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048AB7D mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p9), At<const int>(p8)));  /* 0x0048AB81 call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048AB86 lea */
    uint32_t p10 = eax;                                                    /* 0x0048AB8A push */
    uint32_t p11 = edx;                                                    /* 0x0048AB8B push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AB8C lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p11), At<const SupplyKindEntry>(p10)));  /* 0x0048AB90 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048AB95 mov */
    ecx = GAME_VAR(uint32_t, 0x007797D4);                         /* 0x0048AB97 mov */
    edx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048AB9D lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x0048ABA1 mov */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048ABA4 lea */
    uint32_t p12 = edx;                                                    /* 0x0048ABA8 push */
    uint32_t p13 = eax;                                                    /* 0x0048ABA9 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048ABAA lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x1Cu);             /* 0x0048ABAE mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p13), At<const uint8_t>(p12)));  /* 0x0048ABB6 call */
    ecx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048ABBB lea */
    uint32_t p14 = eax;                                                    /* 0x0048ABBF push */
    uint32_t p15 = ecx;                                                    /* 0x0048ABC0 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048ABC1 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x1u);                /* 0x0048ABC5 mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p15), At<const CSupplyKindMap>(p14)));  /* 0x0048ABCA call */
    esi = AddressOf(&At<CBuildingSupplyPriority>(esi)->Table());                                                           /* 0x0048ABCF add */
    edx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048ABD2 lea */
    uint32_t p16 = eax;                                                    /* 0x0048ABD6 push */
    uint32_t p17 = edx;                                                    /* 0x0048ABD7 push */
    ecx = esi;                                                             /* 0x0048ABD8 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x2u);                /* 0x0048ABDA mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p17), At<const SupplyKindTableEntry>(p16)));  /* 0x0048ABDF call */
    edi = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048ABE4 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048ABE6 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x1u);                /* 0x0048ABEA mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048ABEF call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048ABF4 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(((uint8_t)ebx));      /* 0x0048ABF8 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048ABFC call */
    eax = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AC01 lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(edi)->value.priorities);                              /* 0x0048AC05 lea */
    uint32_t p18 = eax;                                                    /* 0x0048AC08 push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p18)));  /* 0x0048AC09 call */
    edi |= 0xFFFFFFFFu;                                                    /* 0x0048AC0E or */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AC11 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048AC15 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048AC19 call */
    ecx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048AC1E lea */
    edx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048AC22 lea */
    uint32_t p19 = ecx;                                                    /* 0x0048AC26 push */
    uint32_t p20 = ebx;                                                    /* 0x0048AC27 push */
    uint32_t p21 = edx;                                                    /* 0x0048AC28 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AC29 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p21), (uint8_t)p20, At<const uint8_t>(p19)));  /* 0x0048AC2D call */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048AC32 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048AC36 lea */
    uint32_t p22 = eax;                                                    /* 0x0048AC3A push */
    uint32_t p23 = ecx;                                                    /* 0x0048AC3B push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048AC3C lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x3u);              /* 0x0048AC40 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x16u);             /* 0x0048AC48 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048AC50 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p23), At<const int>(p22)));  /* 0x0048AC54 call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048AC59 lea */
    uint32_t p24 = eax;                                                    /* 0x0048AC5D push */
    uint32_t p25 = edx;                                                    /* 0x0048AC5E push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AC5F lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p25), At<const SupplyKindEntry>(p24)));  /* 0x0048AC63 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048AC68 mov */
    ecx = GAME_VAR(uint32_t, 0x00779774);                         /* 0x0048AC6A mov */
    edx = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048AC70 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x0048AC74 mov */
    eax = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048AC77 lea */
    uint32_t p26 = edx;                                                    /* 0x0048AC7B push */
    uint32_t p27 = eax;                                                    /* 0x0048AC7C push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048AC7D lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x3u);              /* 0x0048AC81 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p27), At<const uint8_t>(p26)));  /* 0x0048AC89 call */
    ecx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048AC8E lea */
    uint32_t p28 = eax;                                                    /* 0x0048AC92 push */
    uint32_t p29 = ecx;                                                    /* 0x0048AC93 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048AC94 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x4u);                /* 0x0048AC98 mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p29), At<const CSupplyKindMap>(p28)));  /* 0x0048AC9D call */
    edx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048ACA2 lea */
    uint32_t p30 = eax;                                                    /* 0x0048ACA6 push */
    uint32_t p31 = edx;                                                    /* 0x0048ACA7 push */
    ecx = esi;                                                             /* 0x0048ACA8 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x5u);                /* 0x0048ACAA mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p31), At<const SupplyKindTableEntry>(p30)));  /* 0x0048ACAF call */
    eax = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048ACB4 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048ACB6 lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(eax);               /* 0x0048ACBA mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x4u);                /* 0x0048ACBE mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048ACC3 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048ACC8 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x3u);                /* 0x0048ACCC mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048ACD1 call */
    ecx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x0048ACD6 mov */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048ACDA lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(ecx)->value.priorities);                                                          /* 0x0048ACDE add */
    uint32_t p32 = edx;                                                    /* 0x0048ACE1 push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p32)));  /* 0x0048ACE2 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048ACE7 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048ACEB mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048ACEF call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048ACF4 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048ACF8 lea */
    uint32_t p33 = eax;                                                    /* 0x0048ACFC push */
    uint32_t p34 = ebx;                                                    /* 0x0048ACFD push */
    uint32_t p35 = ecx;                                                    /* 0x0048ACFE push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048ACFF lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p35), (uint8_t)p34, At<const uint8_t>(p33)));  /* 0x0048AD03 call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048AD08 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x6u);              /* 0x0048AD0C mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x14u);             /* 0x0048AD14 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048AD1C mov */
    uint32_t p36 = edx;                                                    /* 0x0048AD20 push */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048AD21 lea */
    uint32_t p37 = eax;                                                    /* 0x0048AD25 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048AD26 lea */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p37), At<const int>(p36)));  /* 0x0048AD2A call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048AD2F lea */
    uint32_t p38 = eax;                                                    /* 0x0048AD33 push */
    uint32_t p39 = ecx;                                                    /* 0x0048AD34 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AD35 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p39), At<const SupplyKindEntry>(p38)));  /* 0x0048AD39 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048AD3E mov */
    edx = GAME_VAR(uint32_t, 0x007794EC);                         /* 0x0048AD40 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048AD46 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x0048AD4A mov */
    eax = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048AD4D lea */
    uint32_t p40 = eax;                                                    /* 0x0048AD51 push */
    uint32_t p41 = ecx;                                                    /* 0x0048AD52 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048AD53 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x1Fu);             /* 0x0048AD57 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p41), At<const uint8_t>(p40)));  /* 0x0048AD5F call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048AD64 lea */
    uint32_t p42 = eax;                                                    /* 0x0048AD68 push */
    uint32_t p43 = edx;                                                    /* 0x0048AD69 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048AD6A lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x7u);                /* 0x0048AD6E mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p43), At<const CSupplyKindMap>(p42)));  /* 0x0048AD73 call */
    uint32_t p44 = eax;                                                    /* 0x0048AD78 push */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048AD79 lea */
    uint32_t p45 = eax;                                                    /* 0x0048AD7D push */
    ecx = esi;                                                             /* 0x0048AD7E mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x8u);                /* 0x0048AD80 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p45), At<const SupplyKindTableEntry>(p44)));  /* 0x0048AD85 call */
    ecx = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048AD8A mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x7u);                /* 0x0048AD8C mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ecx);               /* 0x0048AD91 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048AD95 lea */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048AD99 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048AD9E lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x6u);                /* 0x0048ADA2 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048ADA7 call */
    edx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x0048ADAC mov */
    eax = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048ADB0 lea */
    uint32_t p46 = eax;                                                    /* 0x0048ADB4 push */
    ecx = AddressOf(&At<SupplyKindTableNode>(edx)->value.priorities);                              /* 0x0048ADB5 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p46)));  /* 0x0048ADB8 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048ADBD lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048ADC1 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048ADC5 call */
    ecx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048ADCA lea */
    edx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048ADCE lea */
    uint32_t p47 = ecx;                                                    /* 0x0048ADD2 push */
    uint32_t p48 = ebx;                                                    /* 0x0048ADD3 push */
    uint32_t p49 = edx;                                                    /* 0x0048ADD4 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048ADD5 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p49), (uint8_t)p48, At<const uint8_t>(p47)));  /* 0x0048ADD9 call */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048ADDE lea */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048ADE2 lea */
    uint32_t p50 = eax;                                                    /* 0x0048ADE6 push */
    uint32_t p51 = ecx;                                                    /* 0x0048ADE7 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048ADE8 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x9u);              /* 0x0048ADEC mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x0048ADF4 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048ADF8 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p51), At<const int>(p50)));  /* 0x0048ADFC call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048AE01 lea */
    uint32_t p52 = eax;                                                    /* 0x0048AE05 push */
    uint32_t p53 = edx;                                                    /* 0x0048AE06 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AE07 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p53), At<const SupplyKindEntry>(p52)));  /* 0x0048AE0B call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048AE10 mov */
    ecx = GAME_VAR(uint32_t, 0x0077940C);                         /* 0x0048AE12 mov */
    edx = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048AE18 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x0048AE1C mov */
    eax = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048AE1F lea */
    uint32_t p54 = edx;                                                    /* 0x0048AE23 push */
    uint32_t p55 = eax;                                                    /* 0x0048AE24 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048AE25 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x13u);             /* 0x0048AE29 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p55), At<const uint8_t>(p54)));  /* 0x0048AE31 call */
    ecx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048AE36 lea */
    uint32_t p56 = eax;                                                    /* 0x0048AE3A push */
    uint32_t p57 = ecx;                                                    /* 0x0048AE3B push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048AE3C lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xAu);                /* 0x0048AE40 mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p57), At<const CSupplyKindMap>(p56)));  /* 0x0048AE45 call */
    edx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048AE4A lea */
    uint32_t p58 = eax;                                                    /* 0x0048AE4E push */
    uint32_t p59 = edx;                                                    /* 0x0048AE4F push */
    ecx = esi;                                                             /* 0x0048AE50 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xBu);                /* 0x0048AE52 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p59), At<const SupplyKindTableEntry>(p58)));  /* 0x0048AE57 call */
    eax = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048AE5C mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048AE5E lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(eax);               /* 0x0048AE62 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xAu);                /* 0x0048AE66 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048AE6B call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048AE70 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x9u);                /* 0x0048AE74 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048AE79 call */
    ecx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x0048AE7E mov */
    edx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AE82 lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(ecx)->value.priorities);                                                          /* 0x0048AE86 add */
    uint32_t p60 = edx;                                                    /* 0x0048AE89 push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p60)));  /* 0x0048AE8A call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AE8F lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048AE93 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048AE97 call */
    eax = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048AE9C lea */
    ecx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048AEA0 lea */
    uint32_t p61 = eax;                                                    /* 0x0048AEA4 push */
    uint32_t p62 = ebx;                                                    /* 0x0048AEA5 push */
    uint32_t p63 = ecx;                                                    /* 0x0048AEA6 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AEA7 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p63), (uint8_t)p62, At<const uint8_t>(p61)));  /* 0x0048AEAB call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048AEB0 lea */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048AEB4 lea */
    uint32_t p64 = edx;                                                    /* 0x0048AEB8 push */
    uint32_t p65 = eax;                                                    /* 0x0048AEB9 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048AEBA lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0xCu);              /* 0x0048AEBE mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x0048AEC6 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048AECA mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p65), At<const int>(p64)));  /* 0x0048AECE call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048AED3 lea */
    uint32_t p66 = eax;                                                    /* 0x0048AED7 push */
    uint32_t p67 = ecx;                                                    /* 0x0048AED8 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AED9 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p67), At<const SupplyKindEntry>(p66)));  /* 0x0048AEDD call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048AEE2 mov */
    edx = GAME_VAR(uint32_t, 0x007795F4);                         /* 0x0048AEE4 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048AEEA lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x0048AEEE mov */
    eax = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048AEF1 lea */
    uint32_t p68 = eax;                                                    /* 0x0048AEF5 push */
    uint32_t p69 = ecx;                                                    /* 0x0048AEF6 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048AEF7 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x14u);             /* 0x0048AEFB mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p69), At<const uint8_t>(p68)));  /* 0x0048AF03 call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048AF08 lea */
    uint32_t p70 = eax;                                                    /* 0x0048AF0C push */
    uint32_t p71 = edx;                                                    /* 0x0048AF0D push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048AF0E lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xDu);                /* 0x0048AF12 mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p71), At<const CSupplyKindMap>(p70)));  /* 0x0048AF17 call */
    uint32_t p72 = eax;                                                    /* 0x0048AF1C push */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048AF1D lea */
    uint32_t p73 = eax;                                                    /* 0x0048AF21 push */
    ecx = esi;                                                             /* 0x0048AF22 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xEu);                /* 0x0048AF24 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p73), At<const SupplyKindTableEntry>(p72)));  /* 0x0048AF29 call */
    ecx = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048AF2E mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xDu);                /* 0x0048AF30 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ecx);               /* 0x0048AF35 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048AF39 lea */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048AF3D call */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xCu);                /* 0x0048AF42 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048AF47 lea */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048AF4B call */
    edx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x0048AF50 mov */
    eax = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AF54 lea */
    uint32_t p74 = eax;                                                    /* 0x0048AF58 push */
    ecx = AddressOf(&At<SupplyKindTableNode>(edx)->value.priorities);                              /* 0x0048AF59 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p74)));  /* 0x0048AF5C call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AF61 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048AF65 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048AF69 call */
    ecx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048AF6E lea */
    edx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048AF72 lea */
    uint32_t p75 = ecx;                                                    /* 0x0048AF76 push */
    uint32_t p76 = ebx;                                                    /* 0x0048AF77 push */
    uint32_t p77 = edx;                                                    /* 0x0048AF78 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AF79 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p77), (uint8_t)p76, At<const uint8_t>(p75)));  /* 0x0048AF7D call */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048AF82 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048AF86 lea */
    uint32_t p78 = eax;                                                    /* 0x0048AF8A push */
    uint32_t p79 = ecx;                                                    /* 0x0048AF8B push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048AF8C lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0xFu);              /* 0x0048AF90 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x0048AF98 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048AF9C mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p79), At<const int>(p78)));  /* 0x0048AFA0 call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048AFA5 lea */
    uint32_t p80 = eax;                                                    /* 0x0048AFA9 push */
    uint32_t p81 = edx;                                                    /* 0x0048AFAA push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AFAB lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p81), At<const SupplyKindEntry>(p80)));  /* 0x0048AFAF call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048AFB4 mov */
    ecx = GAME_VAR(uint32_t, 0x0077944C);                         /* 0x0048AFB6 mov */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048AFBC lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x0048AFC0 mov */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048AFC3 lea */
    uint32_t p82 = edx;                                                    /* 0x0048AFC7 push */
    uint32_t p83 = eax;                                                    /* 0x0048AFC8 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048AFC9 lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x14u);             /* 0x0048AFCD mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048AFD5 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p83), At<const int>(p82)));  /* 0x0048AFD9 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048AFDE lea */
    uint32_t p84 = eax;                                                    /* 0x0048AFE2 push */
    uint32_t p85 = ecx;                                                    /* 0x0048AFE3 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048AFE4 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p85), At<const SupplyKindEntry>(p84)));  /* 0x0048AFE8 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048AFED mov */
    edx = GAME_VAR(uint32_t, 0x0077956C);                         /* 0x0048AFEF mov */
    ecx = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048AFF5 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x0048AFF9 mov */
    eax = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048AFFC lea */
    uint32_t p86 = eax;                                                    /* 0x0048B000 push */
    uint32_t p87 = ecx;                                                    /* 0x0048B001 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048B002 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x15u);             /* 0x0048B006 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p87), At<const uint8_t>(p86)));  /* 0x0048B00E call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048B013 lea */
    uint32_t p88 = eax;                                                    /* 0x0048B017 push */
    uint32_t p89 = edx;                                                    /* 0x0048B018 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048B019 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x10u);               /* 0x0048B01D mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p89), At<const CSupplyKindMap>(p88)));  /* 0x0048B022 call */
    uint32_t p90 = eax;                                                    /* 0x0048B027 push */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048B028 lea */
    uint32_t p91 = eax;                                                    /* 0x0048B02C push */
    ecx = esi;                                                             /* 0x0048B02D mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x11u);               /* 0x0048B02F mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p91), At<const SupplyKindTableEntry>(p90)));  /* 0x0048B034 call */
    ecx = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048B039 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x10u);               /* 0x0048B03B mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ecx);               /* 0x0048B040 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048B044 lea */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048B048 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048B04D lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0xFu);                /* 0x0048B051 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048B056 call */
    edx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x0048B05B mov */
    eax = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048B05F lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(edx)->value.priorities);                              /* 0x0048B063 lea */
    uint32_t p92 = eax;                                                    /* 0x0048B066 push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p92)));  /* 0x0048B067 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048B06C lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048B070 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048B074 call */
    ecx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048B079 lea */
    edx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048B07D lea */
    uint32_t p93 = ecx;                                                    /* 0x0048B081 push */
    uint32_t p94 = ebx;                                                    /* 0x0048B082 push */
    uint32_t p95 = edx;                                                    /* 0x0048B083 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048B084 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p95), (uint8_t)p94, At<const uint8_t>(p93)));  /* 0x0048B088 call */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048B08D lea */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048B091 lea */
    uint32_t p96 = eax;                                                    /* 0x0048B095 push */
    uint32_t p97 = ecx;                                                    /* 0x0048B096 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048B097 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x12u);             /* 0x0048B09B mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x0048B0A3 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048B0A7 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p97), At<const int>(p96)));  /* 0x0048B0AB call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048B0B0 lea */
    uint32_t p98 = eax;                                                    /* 0x0048B0B4 push */
    uint32_t p99 = edx;                                                    /* 0x0048B0B5 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048B0B6 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p99), At<const SupplyKindEntry>(p98)));  /* 0x0048B0BA call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048B0BF mov */
    ecx = GAME_VAR(uint32_t, 0x00779834);                         /* 0x0048B0C1 mov */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048B0C7 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x0048B0CB mov */
    eax = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048B0CE lea */
    uint32_t p100 = edx;                                                   /* 0x0048B0D2 push */
    uint32_t p101 = eax;                                                   /* 0x0048B0D3 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048B0D4 lea */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x14u);             /* 0x0048B0D8 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048B0E0 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p101), At<const int>(p100)));  /* 0x0048B0E4 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048B0E9 lea */
    uint32_t p102 = eax;                                                   /* 0x0048B0ED push */
    uint32_t p103 = ecx;                                                   /* 0x0048B0EE push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048B0EF lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p103), At<const SupplyKindEntry>(p102)));  /* 0x0048B0F3 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048B0F8 mov */
    edx = GAME_VAR(uint32_t, 0x0077948C);                         /* 0x0048B0FA mov */
    ecx = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048B100 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)edx;               /* 0x0048B104 mov */
    eax = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048B107 lea */
    uint32_t p104 = eax;                                                   /* 0x0048B10B push */
    uint32_t p105 = ecx;                                                   /* 0x0048B10C push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048B10D lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0x16u);             /* 0x0048B111 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p105), At<const uint8_t>(p104)));  /* 0x0048B119 call */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048B11E lea */
    uint32_t p106 = eax;                                                   /* 0x0048B122 push */
    uint32_t p107 = edx;                                                   /* 0x0048B123 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048B124 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x13u);               /* 0x0048B128 mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p107), At<const CSupplyKindMap>(p106)));  /* 0x0048B12D call */
    uint32_t p108 = eax;                                                   /* 0x0048B132 push */
    eax = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048B133 lea */
    uint32_t p109 = eax;                                                   /* 0x0048B137 push */
    ecx = esi;                                                             /* 0x0048B138 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x14u);               /* 0x0048B13A mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p109), At<const SupplyKindTableEntry>(p108)));  /* 0x0048B13F call */
    ecx = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048B144 mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x13u);               /* 0x0048B146 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ecx);               /* 0x0048B14B mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048B14F lea */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048B153 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048B158 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x12u);               /* 0x0048B15C mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048B161 call */
    edx = (*(uint32_t *)(uintptr_t)(frame + 412));                         /* 0x0048B166 mov */
    eax = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048B16A lea */
    uint32_t p110 = eax;                                                   /* 0x0048B16E push */
    ecx = AddressOf(&At<SupplyKindTableNode>(edx)->value.priorities);                              /* 0x0048B16F lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p110)));  /* 0x0048B172 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048B177 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048B17B mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048B17F call */
    ecx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048B184 lea */
    edx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048B188 lea */
    uint32_t p111 = ecx;                                                   /* 0x0048B18C push */
    uint32_t p112 = ebx;                                                   /* 0x0048B18D push */
    uint32_t p113 = edx;                                                   /* 0x0048B18E push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048B18F lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p113), (uint8_t)p112, At<const uint8_t>(p111)));  /* 0x0048B193 call */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048B198 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048B19C lea */
    uint32_t p114 = eax;                                                   /* 0x0048B1A0 push */
    uint32_t p115 = ecx;                                                   /* 0x0048B1A1 push */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048B1A2 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x15u);             /* 0x0048B1A6 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(0x24u);             /* 0x0048B1AE mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048B1B6 mov */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p115), At<const int>(p114)));  /* 0x0048B1BA call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048B1BF lea */
    uint32_t p116 = eax;                                                   /* 0x0048B1C3 push */
    uint32_t p117 = edx;                                                   /* 0x0048B1C4 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048B1C5 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p117), At<const SupplyKindEntry>(p116)));  /* 0x0048B1C9 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048B1CE mov */
    ecx = GAME_VAR(uint32_t, 0x0077950C);                         /* 0x0048B1D0 mov */
    edx = (uint32_t)(uintptr_t)(frame + 409);                              /* 0x0048B1D6 lea */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x0048B1DA mov */
    eax = (uint32_t)(uintptr_t)(frame + 408);                              /* 0x0048B1DD lea */
    uint32_t p118 = edx;                                                   /* 0x0048B1E1 push */
    uint32_t p119 = eax;                                                   /* 0x0048B1E2 push */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048B1E3 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebp);               /* 0x0048B1E7 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p119), At<const uint8_t>(p118)));  /* 0x0048B1EB call */
    ecx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048B1F0 lea */
    uint32_t p120 = eax;                                                   /* 0x0048B1F4 push */
    uint32_t p121 = ecx;                                                   /* 0x0048B1F5 push */
    ecx = (uint32_t)(uintptr_t)(frame + 480);                              /* 0x0048B1F6 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x16u);               /* 0x0048B1FA mov */
    eax = AddressOf(At<SupplyKindTableEntry>(ecx)->Construct(At<const int>(p121), At<const CSupplyKindMap>(p120)));  /* 0x0048B1FF call */
    edx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048B204 lea */
    uint32_t p122 = eax;                                                   /* 0x0048B208 push */
    uint32_t p123 = edx;                                                   /* 0x0048B209 push */
    ecx = esi;                                                             /* 0x0048B20A mov */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x17u);               /* 0x0048B20C mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->Insert(At<TableInsertResult>(p123), At<const SupplyKindTableEntry>(p122)));  /* 0x0048B211 call */
    ebp = AddressOf(At<TableInsertResult>(eax)->node);                          /* 0x0048B216 mov */
    ecx = (uint32_t)(uintptr_t)(frame + 484);                              /* 0x0048B218 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x16u);               /* 0x0048B21C mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048B221 call */
    ecx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048B226 lea */
    *(uint8_t *)(uintptr_t)(frame + 508) = (uint8_t)(0x15u);               /* 0x0048B22A mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048B22F call */
    eax = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048B234 lea */
    ecx = AddressOf(&At<SupplyKindTableNode>(ebp)->value.priorities);                              /* 0x0048B238 lea */
    uint32_t p124 = eax;                                                   /* 0x0048B23B push */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p124)));  /* 0x0048B23C call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048B241 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048B245 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048B249 call */
    ecx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048B24E lea */
    edx = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048B252 lea */
    uint32_t p125 = ecx;                                                   /* 0x0048B256 push */
    uint32_t p126 = ebx;                                                   /* 0x0048B257 push */
    uint32_t p127 = edx;                                                   /* 0x0048B258 push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048B259 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Construct(At<const uint8_t>(p127), (uint8_t)p126, At<const uint8_t>(p125)));  /* 0x0048B25D call */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048B262 lea */
    ecx = (uint32_t)(uintptr_t)(frame + 412);                              /* 0x0048B266 lea */
    ebp = 0x24u;                                                           /* 0x0048B26A mov */
    uint32_t p128 = eax;                                                   /* 0x0048B26F push */
    uint32_t p129 = ecx;                                                   /* 0x0048B270 push */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x18u);             /* 0x0048B271 mov */
    *(uint32_t *)(uintptr_t)(frame + 412) = (uint32_t)(ebp);               /* 0x0048B279 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048B27D mov */
    ecx = (uint32_t)(uintptr_t)(frame + 440);                              /* 0x0048B281 lea */
    eax = AddressOf(At<SupplyKindEntry>(ecx)->Construct(At<const int>(p129), At<const int>(p128)));  /* 0x0048B285 call */
    edx = (uint32_t)(uintptr_t)(frame + 424);                              /* 0x0048B28A lea */
    uint32_t p130 = eax;                                                   /* 0x0048B28E push */
    uint32_t p131 = edx;                                                   /* 0x0048B28F push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048B290 lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Insert(At<MapInsertResult>(p131), At<const SupplyKindEntry>(p130)));  /* 0x0048B294 call */
    eax = AddressOf(At<MapInsertResult>(eax)->node);                          /* 0x0048B299 mov */
    ecx = GAME_VAR(uint32_t, 0x00779714);                         /* 0x0048B29B mov */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048B2A1 lea */
    ebx = 0x10u;                                                           /* 0x0048B2A5 mov */
    At<SupplyKindNode>(eax)->value.priority = (int)ecx;               /* 0x0048B2AA mov */
    uint32_t p132 = edx;                                                   /* 0x0048B2AD push */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048B2AE lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048B2B2 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->At(At<const int>(p132)));  /* 0x0048B2B6 call */
    ecx = GAME_VAR(uint32_t, 0x007795AC);                         /* 0x0048B2BB mov */
    edx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048B2C1 lea */
    *At<int>(eax) = (int)ecx;                /* 0x0048B2C5 mov */
    uint32_t p133 = edx;                                                   /* 0x0048B2C7 push */
    ecx = esi;                                                             /* 0x0048B2C8 mov */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(0xCu);              /* 0x0048B2CA mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->At(At<const int>(p133)));  /* 0x0048B2D2 call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048B2D7 lea */
    uint32_t p134 = ecx;                                                   /* 0x0048B2DB push */
    ecx = eax;                                                             /* 0x0048B2DC mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p134)));  /* 0x0048B2DE call */
    ecx = (uint32_t)(uintptr_t)(frame + 448);                              /* 0x0048B2E3 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048B2E7 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048B2EB call */
    edx = (uint32_t)(uintptr_t)(frame + 411);                              /* 0x0048B2F0 lea */
    eax = (uint32_t)(uintptr_t)(frame + 410);                              /* 0x0048B2F4 lea */
    uint32_t p135 = edx;                                                   /* 0x0048B2F8 push */
    uint32_t p136 = eax;                                                   /* 0x0048B2F9 push */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x0048B2FA lea */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->ConstructUnique(At<const uint8_t>(p136), At<const uint8_t>(p135)));  /* 0x0048B2FE call */
    ecx = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048B303 lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(0x19u);             /* 0x0048B307 mov */
    uint32_t p137 = ecx;                                                   /* 0x0048B30F push */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x0048B310 lea */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebp);               /* 0x0048B314 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->At(At<const int>(p137)));  /* 0x0048B318 call */
    edx = GAME_VAR(uint32_t, 0x0077958C);                         /* 0x0048B31D mov */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x0048B323 lea */
    *At<int>(eax) = (int)edx;                /* 0x0048B327 mov */
    eax = (uint32_t)(uintptr_t)(frame + 416);                              /* 0x0048B329 lea */
    uint32_t p138 = eax;                                                   /* 0x0048B32D push */
    *(uint32_t *)(uintptr_t)(frame + 416) = (uint32_t)(ebx);               /* 0x0048B32E mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->At(At<const int>(p138)));  /* 0x0048B332 call */
    ecx = GAME_VAR(uint32_t, 0x0077946C);                         /* 0x0048B337 mov */
    edx = (uint32_t)(uintptr_t)(frame + 420);                              /* 0x0048B33D lea */
    *At<int>(eax) = (int)ecx;                /* 0x0048B341 mov */
    uint32_t p139 = edx;                                                   /* 0x0048B343 push */
    ecx = esi;                                                             /* 0x0048B344 mov */
    *(uint32_t *)(uintptr_t)(frame + 420) = (uint32_t)(0xDu);              /* 0x0048B346 mov */
    eax = AddressOf(At<CSupplyKindTable>(ecx)->At(At<const int>(p139)));  /* 0x0048B34E call */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x0048B353 lea */
    uint32_t p140 = ecx;                                                   /* 0x0048B357 push */
    ecx = eax;                                                             /* 0x0048B358 mov */
    eax = AddressOf(At<CSupplyKindMap>(ecx)->Assign(At<const CSupplyKindMap>(p140)));  /* 0x0048B35A call */
    ecx = (uint32_t)(uintptr_t)(frame + 464);                              /* 0x0048B35F lea */
    *(uint32_t *)(uintptr_t)(frame + 508) = (uint32_t)(edi);               /* 0x0048B363 mov */
    At<CSupplyKindMap>(ecx)->Destroy();                                               /* 0x0048B367 call */
}



/* 0x488B30 hook entry */
void CC_FASTCALL S4R_CBuildingSupplyPriority_InitCommon(game::ecosector::CBuildingSupplyPriority *self)
{
    self->InitCommon();
}
