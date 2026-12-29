/* io/ISaveChunkObject.hpp - an object the save files read and write as a chunk. CMapFile calls slot 0 (load) and slot 1
 * (save) on the pointer it gets, both stdcall with the stream as their argument. Namespace io. */
#ifndef S4R_ISAVECHUNKOBJECT_HPP
#define S4R_ISAVECHUNKOBJECT_HPP

#include "msvc6.h"

namespace io {
namespace stream {
class CMemStream;
}

class ISaveChunkObject {
public:
    virtual void CC_STDCALL Load(stream::CMemStream &stream) = 0; /* slot 0 */
    virtual void CC_STDCALL Save(stream::CMemStream &stream) = 0; /* slot 1 */
};

} /* namespace io */

#endif
