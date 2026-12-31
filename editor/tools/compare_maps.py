"""Compares two map files (.map / .edm) chunk by chunk on the unpacked data.

usage: python -I editor\\tools\\compare_maps.py <first> <second>

Saved files cannot be compared byte by byte (two saves of one map by the original editor differ), so this unpacks
every chunk and leaves out the ones that vary between such saves. The format is that of the game (common\\io): the headers are encrypted with the archive key
(io/Cipher.cpp), the data is in the packed format (io/PackedDecoder.cpp). Exit code 1 when the files differ.
"""
import pathlib
import re
import struct
import sys

SOURCES = pathlib.Path(__file__).resolve().parents[2] / "common" / "io"


def first_tables():
    """kFirstGroups and kFirstSorted (as symbols) from the decoder's table file."""
    text = (SOURCES / "PackedDecoderTables.inc").read_text()
    text = re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S)

    def numbers(name):
        body = re.search(name + r"\b[^=]*=\s*\{(.*?)\};", text, re.S).group(1)
        return [int(value.rstrip("uU"), 0) for value in re.findall(r"0x[0-9A-Fa-f]+u?|\d+u?", body)]

    groups = numbers("kFirstGroups")
    # the sorted symbols are written as SymbolPair(low, high)
    body = re.search(r"kFirstSorted\b[^=]*=\s*\{(.*?)\};", text, re.S).group(1)
    symbols = [int(value, 0) for pair in re.findall(r"SymbolPair\(\s*(\w+)\s*,\s*(\w+)\s*\)", body) for value in pair]
    assert len(groups) == 32 and len(symbols) >= 0x112, "unexpected table file"
    return groups, symbols


FIRST_GROUPS, FIRST_SORTED = first_tables()
LENGTH_CODES = [(1, 8), (2, 10), (3, 14), (4, 22), (5, 38), (6, 70), (7, 134), (8, 262)]
DISTANCE_CODES = [(0, 0), (0, 1), (1, 2), (2, 4), (3, 8), (4, 16), (5, 32), (6, 64)]
SYMBOL_COUNT = 0x112
NEW_TABLE, END = 0x110, 0x111


def decrypt(data, key=b"01234567890123456789"):
    """CBlockCipher::DecryptWithKey (io/Cipher.cpp) for a key of at least 12 characters."""
    w = [0x13579BDF, 0x2468ACE0, 0xFDB97531, 0x80000062, 0x40000020, 0x10000002,
         0x7FFFFFFF, 0x3FFFFFFF, 0x0FFFFFFF, 0x80000000, 0xC0000000, 0xF0000000]
    for i in range(4):
        for register in range(3):
            w[register] = ((w[register] << 8) | key[i + 4 * register]) & 0xFFFFFFFF
    result = bytearray()
    for byte in data:
        previous, bit, out = w[1] & 1, w[2] & 1, 0
        for _ in range(8):
            if w[0] & 1:
                w[0] = ((w[3] ^ w[0]) >> 1) | w[9]
                if w[1] & 1:
                    w[1], previous = ((w[4] ^ w[1]) >> 1) | w[10], 1
                else:
                    w[1], previous = (w[1] >> 1) & w[7], 0
            else:
                w[0] = (w[0] >> 1) & w[6]
                if w[2] & 1:
                    w[2], bit = ((w[5] ^ w[2]) >> 1) | w[11], 1
                else:
                    w[2], bit = (w[2] >> 1) & w[8], 0
            out = ((out << 1) | (bit ^ previous)) & 0xFF
        result.append(byte ^ out)
    return bytes(result)


def unpack(packed, size):
    """PackedDecoder::Decode: 4 bits of group, the group's bits, literals and matches until the end symbol."""
    total = len(packed) * 8
    position = 0
    padded = packed + bytes(8)

    def take(count):
        nonlocal position
        if position + count > total:
            raise ValueError("packed data ends early")
        # only the bytes the bits lie in: shifting the whole input for every code takes minutes on a large chunk
        start = position >> 3
        window = int.from_bytes(padded[start:start + 8], "big")
        value = (window >> (64 - (position & 7) - count)) & ((1 << count) - 1)
        position += count
        return value

    groups = list(FIRST_GROUPS)
    symbols = list(FIRST_SORTED[:SYMBOL_COUNT])
    counts = [0] * SYMBOL_COUNT
    out = bytearray()
    while True:
        group = take(4)
        length, base = groups[2 * group], groups[2 * group + 1]
        symbol = symbols[base + (take(length) if length else 0)]
        counts[symbol] = (counts[symbol] + 1) & 0xFFFF
        if symbol < 0x100:
            out.append(symbol)
        elif symbol == NEW_TABLE:
            signed = [count - 0x10000 if count & 0x8000 else count for count in counts]
            symbols = sorted(range(SYMBOL_COUNT), key=lambda i: (signed[i], i), reverse=True)
            counts = [(count >> 1) & 0xFFFF for count in signed]
            bits, base = 0, 0
            for index in range(16):
                while not take(1):
                    bits += 1
                groups[2 * index], groups[2 * index + 1] = bits, base
                base += 1 << bits
        elif symbol == END:
            # a block ends on a byte boundary; the tables and the history carry over into the next one
            position = (position + 7) // 8 * 8
            if position >= total:
                break
        else:
            if symbol < 0x108:
                match = symbol - 0x100
            else:
                extra, base = LENGTH_CODES[symbol - 0x108]
                match = base + take(extra)
            extra, base = DISTANCE_CODES[take(3)]
            high = take(8) << (extra + 1)
            distance = (high | take(extra + 1)) + base * 0x200
            for _ in range(match + 4):
                out.append(out[-distance] if distance <= len(out) else 0)
        if len(out) > size:
            raise ValueError("more data than the chunk header says")
    if len(out) != size:
        raise ValueError("unpacked %d bytes, the header says %d" % (len(out), size))
    return bytes(out)


def chunks(path):
    data = pathlib.Path(path).read_bytes()
    offset = 8
    result = []
    while offset + 24 <= len(data):
        kind, packed_size, unpacked_size, first, second, parameter = struct.unpack("<6I", decrypt(data[offset:offset + 24]))
        offset += 24
        if kind & 0xFFFF == 0:
            break
        packed = data[offset:offset + packed_size]
        offset += packed_size
        # Filler chunks of random types (0x100 and above, the game skips them) and the editor map chunk 0x40 differ
        # between two saves of one map by the original editor.
        if kind & 0xFFFF >= 0x100 or kind & 0xFFFF == 0x40:
            continue
        body = packed if unpacked_size == 0xFFFFFFFF else unpack(packed, unpacked_size)
        if kind & 0xFFFF == 0x42 and len(body) == 20:
            # the original saves uninitialized stack in bytes 6 to 0x11 and 0x13; the rebuild writes zeros
            body = body[:6] + bytes(12) + body[0x12:0x13] + bytes(1)
        result.append((kind, parameter, body))
    return result


def main():
    first, second = chunks(sys.argv[1]), chunks(sys.argv[2])
    differs = len(first) != len(second)
    print("chunks: %d and %d" % (len(first), len(second)))
    for (kind, parameter, body), (other_kind, other_parameter, other_body) in zip(first, second):
        if (kind, parameter, body) == (other_kind, other_parameter, other_body):
            continue
        differs = True
        places = [i for i, (a, b) in enumerate(zip(body, other_body)) if a != b]
        print("chunk type %#x/%#x: parameter %d/%d, sizes %d/%d, %d bytes differ, first at %s" % (
            kind, other_kind, parameter, other_parameter, len(body), len(other_body), len(places), places[:8]))
    print("different" if differs else "identical")
    return 1 if differs else 0


if __name__ == "__main__":
    sys.exit(main())
