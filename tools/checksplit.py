# usage: checksplit.py build\S4Rebuild.dll
# An exe address (EXE_ADDRESS, src\engine\ExeImage.hpp) is a relocated dword into the placeholder array S4R_ExeImage,
# which is rewritten for the running exe. An optimisation that keeps only the start of the array in that dword and the
# offset in a register (loop strength reduction, a choice between two addresses, the vectoriser's overlap checks) leaves
# the offset of 2.50.1516 in place on every other build. Exit code 1 if the DLL holds more dwords that name the start of
# the array than the two of the patching code and its marker.
import struct
import sys

import pefile

dll = pefile.PE(sys.argv[1])
image = dll.get_memory_mapped_image()
base = dll.OPTIONAL_HEADER.ImageBase
marker = image.index(struct.pack("<II", 0x45345253, 0x72616D6B))
array = struct.unpack_from("<I", image, marker + 8)[0] - base
lost = [entry.rva for block in dll.DIRECTORY_ENTRY_BASERELOC for entry in block.entries
        if entry.type == 3 and 0 <= struct.unpack_from("<I", image, entry.rva)[0] - base - array < 0x1000]
print("exe address constants that lost their offset: %d" % max(len(lost) - 2, 0))
if len(lost) != 2:
    print("dwords naming the start of S4R_ExeImage (RVA): " + ", ".join("%X" % rva for rva in lost))
    sys.exit(1)
