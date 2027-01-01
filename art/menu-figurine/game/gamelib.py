"""Reads files out of the game's gfx.lib (the table as in common/io/archive; the sprite indexes are stored unpacked)."""
import os
import struct

# the game folder, six levels above this one (Exe/decomp/rebuild/art/menu-figurine/game)
GAME = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), *['..'] * 6))


class Library:
    def __init__(self, path):
        self.data = data = open(path, 'rb').read()
        table = struct.unpack_from('<I', data, len(data) - 4)[0]
        _, block, dir_bytes, dir_count, file_bytes, file_count = struct.unpack_from('<6I', data, table)
        assert block == 0x1000
        p = table + 0x18
        directories = data[p:p + dir_bytes].split(b'\0')[:dir_count]
        p += dir_bytes
        names = data[p:p + file_bytes].split(b'\0')[:file_count]
        p += file_bytes
        self.files = {}
        for i in range(file_count):
            offset, stored, _, directory, _, flags, _, _ = struct.unpack_from('<IIIHHHHI', data, p + i * 0x18)
            prefix = '' if directory == 0xFFFF else directories[directory].decode('latin1') + '\\'
            self.files[(prefix + names[i].decode('latin1')).lower()] = (offset, stored, flags)

    def read(self, name):
        offset, stored, flags = self.files[name.lower()]
        assert not flags & 3, name + ' is packed or encrypted'
        return self.data[offset:offset + stored]
