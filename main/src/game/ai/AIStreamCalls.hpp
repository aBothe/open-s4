/* game/ai/AIStreamCalls.hpp - the calls the AI's save and load make on the stream (io::stream::CMemStream, its vtable
   slots: 1 ReadIndex, 2 ReadDword, 3 ReadDwordExpect, 5 WriteDword, 6 WriteTag; io/stream/CMemStream.hpp). Shared by
   CAIMain_Save.cpp (the manager's save and load) and agents::CAIAgent.cpp (the agents' save and load). All are stdcall on the stream. */
#ifndef S4R_AISTREAMCALLS_HPP
#define S4R_AISTREAMCALLS_HPP

#include "msvc6.h"

namespace game::ai::stream {

inline uint32_t StreamReadDword(void *s)
{
    return ((uint32_t (CC_STDCALL *)(void *))VFUNC(s, 2))(s);
}

inline uint32_t StreamReadIndex(void *s, uint32_t minValue, uint32_t maxValue)
{
    return ((uint32_t (CC_STDCALL *)(void *, uint32_t, uint32_t))VFUNC(s, 1))(s, minValue, maxValue);
}

inline void StreamReadDwordExpect(void *s, uint32_t expected)
{
    ((void (CC_STDCALL *)(void *, uint32_t))VFUNC(s, 3))(s, expected);
}

inline void StreamWriteDword(void *s, uint32_t v)
{
    ((void (CC_STDCALL *)(void *, uint32_t))VFUNC(s, 5))(s, v);
}

inline void StreamWriteTag(void *s, uint32_t v)
{
    ((void (CC_STDCALL *)(void *, uint32_t))VFUNC(s, 6))(s, v);
}

}

#endif
