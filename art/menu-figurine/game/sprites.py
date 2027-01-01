"""Extracts the carrier's walk frames of the Romans from the game's graphics, as PNG files.

Run: python sprites.py [job]      (job 1: walking with empty hands)
Writes carrier/<job>/d<direction>f<frame>.png on one canvas with a common hot spot, and carrier/<job>/sheet.png
(a row per direction, enlarged 4 times).
"""
import os
import struct
import sys
import zlib

from gamelib import GAME, Library

HERE = os.path.dirname(os.path.abspath(__file__))
CANVAS, HOT = (64, 72), (32, 60)  # size of a written frame and where the sprite's hot spot lies on it
SHADOW = (0, 0, 0, 90)


def png(path, width, height, pixels):
    def chunk(kind, body):
        return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))
    rows = b''.join(b'\0' + bytes(c for p in pixels[y * width:(y + 1) * width] for c in p) for y in range(height))
    with open(path, 'wb') as out:
        out.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 6, 0, 0, 0)) +
                  chunk(b'IDAT', zlib.compress(rows)) + chunk(b'IEND', b''))


class Settlers:
    def __init__(self, race=0):
        library = Library(os.path.join(GAME, 'gfx.lib'))
        number = 20 + race

        def entries(extension):
            data = library.read('gfx\\%d.%s' % (number, extension))
            return struct.unpack('<%dI' % ((len(data) - 20) // 4), data[20:])

        self.sil, self.jil, self.dil, self.gil, self.pi = [entries(x) for x in ('sil', 'jil', 'dil', 'gil', 'pi2')]
        self.palette = library.read('gfx\\%d.p26' % number)
        with open(os.path.join(GAME, 'Gfx', '%d.gfx' % number), 'rb') as f:
            self.images = f.read()

    def directions(self, job):
        """The frames of a job: per direction a list of image offsets."""
        d = (self.jil[job] - 20) // 4
        starts = [(self.dil[d + k] - 20) // 4 for k in range(6)]
        count = starts[1] - starts[0]
        return [[self.gil[s + f] for f in range(count)] for s in starts]

    def decode(self, job, offset):
        """One image: width, height, hot spot and its RGBA pixels."""
        width, height, left, top = struct.unpack_from('<BBbb', self.images, offset)
        pixels, p = [], offset + 8
        while len(pixels) < width * height:
            value = self.images[p]
            p += 1
            if value < 2:
                pixels += [(0, 0, 0, 0) if value == 0 else SHADOW] * self.images[p]
                p += 1
            else:
                c, = struct.unpack_from('<H', self.palette, self.pi[job] + 2 * value)
                r, g, b = c >> 11, c >> 5 & 63, c & 31
                pixels.append((r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2, 255))
        return width, height, left, top, pixels[:width * height]

    def frame(self, job, offset):
        """One image on the canvas, the hot spot at HOT."""
        width, height, left, top, pixels = self.decode(job, offset)
        canvas = [(0, 0, 0, 0)] * (CANVAS[0] * CANVAS[1])
        for y in range(height):
            for x in range(width):
                cx, cy = x - left + HOT[0], y - top + HOT[1]
                if 0 <= cx < CANVAS[0] and 0 <= cy < CANVAS[1]:
                    canvas[cy * CANVAS[0] + cx] = pixels[y * width + x]
        return canvas


def sheet(path, rows, scale=4, background=(110, 130, 80, 255)):
    w, h = CANVAS
    width, height = w * len(rows[0]) * scale, h * len(rows) * scale
    out = [background] * (width * height)
    for r, row in enumerate(rows):
        for c, frame in enumerate(row):
            for y in range(h * scale):
                for x in range(w * scale):
                    p = frame[y // scale * w + x // scale]
                    if p[3]:
                        a = p[3] / 255
                        out[(r * h * scale + y) * width + c * w * scale + x] = tuple(
                            int(p[i] * a + background[i] * (1 - a)) for i in range(3)) + (255,)
    png(path, width, height, out)


def main():
    job = int(sys.argv[1]) if len(sys.argv) > 1 else 1
    settlers = Settlers()
    target = os.path.join(HERE, 'carrier', str(job))
    os.makedirs(target, exist_ok=True)
    rows = []
    for d, offsets in enumerate(settlers.directions(job)):
        rows.append([settlers.frame(job, o) for o in offsets])
        for f, frame in enumerate(rows[-1]):
            png(os.path.join(target, 'd%df%02d.png' % (d, f)), *CANVAS, frame)
    sheet(os.path.join(target, 'sheet.png'), rows)
    print('job', job, 'frames', len(rows[0]))


if __name__ == '__main__':
    main()
