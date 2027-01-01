"""Exports the menu pictures the figurine is made from, out of the game's Gfx files, as PNG files.

Run: python menu.py      (writes ../gfx<file>-<picture>.png; ../raw/extract.py reads them)
"""
import os
import struct
import sys

sys.dont_write_bytecode = True
from gamelib import GAME, Library  # noqa: E402
from sprites import png  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
SIZE = (800, 600)
# (Gfx file, picture, suffix of the written name); 42 is the menu without the figurine
PICTURES = ((0, 42, '-empty'), (0, 43, ''), (0, 45, ''), (0, 46, ''), (0, 47, ''), (0, 48, ''), (18, 56, ''))


def paths():
    return [os.path.join(HERE, '..', 'gfx%02d-%03d%s.png' % p) for p in PICTURES]


def main():
    library = Library(os.path.join(GAME, 'gfx.lib'))

    def read(number, extension):
        """The indexes lie in gfx.lib or, as those of Gfx/18, beside the pictures."""
        name = 'gfx\\%d.%s' % (number, extension)
        if name in library.files:
            return library.read(name)
        with open(os.path.join(GAME, 'Gfx', '%d.%s' % (number, extension)), 'rb') as f:
            return f.read()

    for (number, picture, _), path in zip(PICTURES, paths()):
        offset, = struct.unpack_from('<I', read(number, 'gil'), 20 + 4 * picture)
        palette_offset, = struct.unpack_from('<I', read(number, 'pil'), 20 + 4 * picture)
        colors = []
        for c in struct.unpack_from('<256H', read(number, 'pa6'), palette_offset):
            colors.append(((c >> 11) * 255 // 31, (c >> 5 & 63) * 255 // 63, (c & 31) * 255 // 31, 255))
        images = read(number, 'gfx')
        width, height = struct.unpack_from('<HH', images, offset)
        assert (width, height) == SIZE, 'Gfx/%d picture %d is %dx%d' % (number, picture, width, height)
        pixels = images[offset + 12:offset + 12 + width * height]
        png(path, width, height, [colors[i] for i in pixels])
        print(os.path.basename(path))


if __name__ == '__main__':
    main()
