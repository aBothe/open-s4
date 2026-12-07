/*
 * PackedEncoder.cpp - the packed format's encoder (io/PackedEncoder.hpp): the state (0x5891C0, 0x59F300, 0x59F390,
 * 0x589210), the block writer (0x59F410: a hash-chain match finder with one candidate per hash, lazy matching, a
 * 64 KB window), the literal and match emitters (0x5A0620, 0x5A06F0), the bit writer (0x5A0A00), the header with the
 * code lengths (0x5A04F0), the code assignment (0x5A01F0), the counts (0x5A00D0), the shell sort (0x5A0010) and the
 * final flush (0x5A0A70). The decoder shares the sort and the counts with the original's loader, not rebuilt here.
 *
 * Layouts and the table data are read from the binary (the default code table at 0x667260, the length codes at
 * 0x6676A8, the distance codes at 0x667760). The translation follows the disassembly: the decompiler's view of the
 * stack context of Block is wrong in places (the context lives on Block's stack), so the field names come from the
 * register uses of the helpers.
 */
#include "s4.h"
#include "io/PackedEncoder.hpp"
#include <string.h>

namespace io {

namespace {

#define PK_DEFAULT_TABLE ((const uint32_t *)0x00667260)  /* 274 dwords: the default code table (len, code) */
#define PK_LEN_TABLE     ((const uint8_t *)0x006676A8)   /* 12-byte entries: sym (u16) +0, bits (i32) +4, base (u16) +8 */
#define PK_DIST_TABLE    ((const uint8_t *)0x00667760)   /* 8-byte entries: bits (i32) +0, code (u16) +4 */

struct LenEntry {
    unsigned sym;
    int      bits;
    unsigned base;
};

inline LenEntry LenAt(unsigned k)
{
    const uint8_t *p = PK_LEN_TABLE + k * 12;
    LenEntry e;
    e.sym  = *(const uint16_t *)(p + 0);
    e.bits = *(const int32_t *)(p + 4);
    e.base = *(const uint16_t *)(p + 8);
    return e;
}

inline uint32_t Rol5(uint32_t x) { return (x << 5) | (x >> 27); }
/* a byte rotated as the original does: (b << 25) | (b >> 7) */
inline uint32_t Rot25(uint32_t b) { return (b << 25) | (b >> 7); }
/* the hash index of a 5-byte hash: 15 bits */
inline unsigned HashIndex(uint32_t h) { return (h * 0x343FDu + 0x269EC3u) >> 17; }

inline int Abs(int v) { return v < 0 ? -v : v; }

/* 0x5A0A10 part: the two bytes of a full accumulator go out (the flush of the original) */
void Flush2(PackedBits &c)
{
    c.out[0] = (uint8_t)(c.acc >> 24);
    c.out[1] = (uint8_t)(c.acc >> 16);
    c.out += 2;
    c.bits -= 16;
    c.acc <<= 16;
}

/* 0x5A0A00: n bits of value, most significant bit first */
void PutBits(PackedBits &c, int nbits, uint32_t value)
{
    c.acc |= value << ((32 - c.bits - nbits) & 31);
    c.bits += nbits;
    if (c.bits >= 16)
        Flush2(c);
}

/* 0x5A0010: the shell sort of the dwords a[1..n] (1-based: the dword is index in the low word, count in the high
 * word, both compared as signed words) */
void ShellSort(uint32_t *a, int n)
{
    int i = 0x28, gap = 0x28;
    for (;;) {
        i++;
        while (n < i) {
            gap = gap / 3;
            i = gap;
            if (gap < 1)
                return;
            i++;
        }
        uint32_t key = a[i];
        int idx = i;
        if (gap < idx) {
            int16_t keyHi = (int16_t)(key >> 16);
            int16_t keyLo = (int16_t)key;
            do {
                uint32_t v = a[idx - gap];
                int d = (int)(int16_t)(v >> 16) - (int)keyHi;
                if (d == 0)
                    d = (int)(int16_t)v - (int)keyLo;
                if (d >= 0)
                    break;
                a[idx] = a[idx - gap];
                idx -= gap;
            } while (gap < idx);
        }
        a[idx] = key;
    }
}

/* 0x5A00D0: the pairs (index, count) of the 274 symbols into out (548 words), the counts halved in the table, the
 * shell sort of the pairs by count; returns the sum of the counts (before halving) */
int CountsSort(PackedCodeTable *H, uint16_t *out)
{
    int sum = 0;
    for (int i = 0; i < 0x112; i++) {
        int16_t cnt = (int16_t)H->counts[i];
        out[2 * i]     = (uint16_t)i;
        out[2 * i + 1] = (uint16_t)cnt;
        sum += cnt;
        H->counts[i] = (uint16_t)(int16_t)(cnt >> 1);
    }
    /* the sort works on the pairs as dwords, one based: element i is pair i-1 */
    ShellSort((uint32_t *)((uint8_t *)out - 4), 0x112);
    return sum;
}

/* 0x5A01F0: the code table of H from the counts: the symbols sorted by count are cut into 16 groups of 2^b
 * symbols (b = the group's bit count, chosen to match the average count), the last two groups by the cheapest cost.
 * Each symbol gets the length b + 4 and the code (group << b) | index. lens[0..15] receives the bit counts (sorted). */
void CodeAssign(PackedCodeTable *H, int *lens)
{
    uint16_t pairs[0x448 / 2];      /* 274 pairs (index, count) of words: the original's short[548] */
    int total = CountsSort(H, pairs);
    int placed = 0;                 /* iVar17: symbols placed so far */
    int *lp = lens - 1;             /* local_46c */
    H->blockLeft = 0x1000;          /* the block counter (0x5A01F0 sets it) */
    int acc = 0;                    /* local_45c: counts placed so far */
    int g = 0;                      /* local_468: groups stored */
    int remGroups = 0x10;           /* local_460 */
    do {
        int k = 0;                  /* iVar12 */
        int cover = 0;              /* iVar16: symbols counted for k */
        int target = (total - acc) / remGroups;
        int sum = 0;                /* local_454 */
        int s;
        for (;;) {
            int size = 1 << (k & 31);
            bool over = 0x112 < size + cover + placed;
            if (over)
                size = 0x112 - placed;
            s = sum;
            if (cover < size) {
                int first = cover + placed;
                size -= cover;
                cover += size;
                for (int j = 0; j < size; j++)
                    s += (int16_t)pairs[(first + j) * 2 + 1];
            }
            if (over || k > 7 || target < s)
                break;
            k++;
            sum = s;
        }
        if (k != 0 && Abs(sum - target) <= Abs(s - target)) {
            k--;
            s = sum;
        }
        int at = g;
        if (remGroups < 0x10) {
            int *pp = lp;
            do {
                if (*pp <= k)
                    break;
                pp[1] = *pp;
                at--;
                pp--;
            } while (0 < at);
        }
        acc += s;
        lens[at] = k;
        lp++;
        placed += 1 << (k & 31);
        g++;
        remGroups--;
    } while (2 < remGroups);

    /* the last two groups: the bit counts that cost least */
    int bestK = 0;                  /* local_46c */
    int bestB = 0;                  /* local_468 */
    int remCount = 0;               /* local_460: counts from placed on */
    if (placed < 0x112) {
        for (int j = placed; j < 0x112; j++)
            remCount += (int16_t)pairs[j * 2 + 1];
    }
    int cum = 0;                    /* iVar6 */
    int sum2 = 0;                   /* iVar7 */
    int b = 1;                      /* iVar8 */
    int k1 = 0;                     /* iVar16 */
    int cost = 0x7FFFFFFF;          /* iVar15 */
    int t = placed + 1;             /* iVar12 */
    while (t < 0x113) {
        if (cum < b) {
            int first = cum + placed;
            int cnt = b - cum;
            cum += cnt;
            for (int j = 0; j < cnt; j++)
                sum2 += (int16_t)pairs[(first + j) * 2 + 1];
        }
        b = 0;
        t = (0x112 - cum) - placed;
        if (1 < t) {
            do {
                b++;
            } while ((1 << (b & 31)) < t);
        }
        int prevCost = cost;
        if (k1 < 9 && b < 9) {
            cost = (remCount - sum2) * b + k1 * sum2;
            if (prevCost <= cost)
                break;
            bestK = k1;
            bestB = b;
        } else {
            cost = prevCost;
        }
        k1++;
        b = 1 << (k1 & 31);
        t = b + cum + placed;
    }

    int at = 0xe;
    int *pp = lens + 0xd;
    do {
        if (*pp <= bestK)
            break;
        pp[1] = *pp;
        at--;
        pp--;
    } while (0 < at);
    lens[at] = bestK;
    at = 0xf;
    pp = lens + 0xe;
    do {
        if (*pp <= bestB)
            break;
        pp[1] = *pp;
        at--;
        pp--;
    } while (0 < at);
    lens[at] = bestB;

    /* the code table: each group gets the symbols of its range */
    int pos = 0;                    /* local_464 */
    int grp = 0;                    /* local_46c */
    do {
        uint32_t v = (uint32_t)lens[grp];
        int bitsG = (int)(v & 0xff);
        int size = 1 << (bitsG & 31);
        int cnt = 0x112 - pos;
        if (size < cnt)
            cnt = size;
        for (int j = 0; j < cnt; j++) {
            uint16_t sym = pairs[(pos + j) * 2];
            H->table[sym].len = (int16_t)((int16_t)v + 4);
            H->table[sym].code = (uint16_t)(((unsigned)grp << (bitsG & 31)) | (unsigned)j);
        }
        pos += size;
        grp++;
    } while (grp < 16);
}

/* 0x5A04F0: the header of a block: the end symbol 272, the code table, then the 16 code lengths as unary deltas;
 * the block counter is restarted (0x5A01F0 sets it to 0x1000) */
void Header(PackedBits &c)
{
    *c.left = 2;
    *c.left -= 1;
    if (*c.left <= 0)
        Header(c); /* the original's branch; not taken (the counter is 1 here) */
    c.counts[0x110] += 1;
    PackedCode e = c.code->table[0x110];
    PutBits(c, e.len, e.code);

    int lens[16];
    CodeAssign(c.code, lens);
    int prev = 0;
    for (int i = 0; i < 16; i++) {
        int v = lens[i];
        int delta = v - prev + 1;
        c.acc |= 1u << ((32 - c.bits - delta) & 31);
        c.bits += delta;
        if (c.bits >= 16)
            Flush2(c);
        prev = v;
    }
}

/* 0x5A0620: n literals (each: a count, a code from the table) */
void EmitLiterals(PackedBits &c, const uint8_t *data, unsigned n)
{
    for (unsigned i = 0; i < n; i++) {
        unsigned sym = data[i];
        *c.left -= 1;
        if (*c.left < 1)
            Header(c);
        c.counts[sym] += 1;
        PackedCode e = c.code->table[sym];
        c.acc |= (uint32_t)e.code << ((32 - c.bits - e.len) & 31);
        c.bits += e.len;
        if (c.bits > 15)
            Flush2(c);
    }
}

/* 0x5A06F0: the literals data[0..k) and then a match: len4 = length - 4, dist = the distance */
void EmitMatch(PackedBits &c, const uint8_t *data, unsigned k, unsigned len4, unsigned dist)
{
    EmitLiterals(c, data, k);
    if (len4 < 8) {
        *c.left -= 1;
        if (*c.left < 1)
            Header(c);
        unsigned sym = (len4 + 0x100) & 0xffff;
        c.counts[sym] += 1;
        PackedCode e = c.code->table[sym];
        c.acc |= (uint32_t)e.code << ((32 - c.bits - e.len) & 31);
        c.bits += e.len;
    } else if (len4 < 0x26) {
        LenEntry le = LenAt((len4 - 8) >> 1);
        *c.left -= 1;
        if (*c.left < 1)
            Header(c);
        unsigned sym = le.sym;
        c.counts[sym] += 1;
        PackedCode e = c.code->table[sym];
        int total = e.len + le.bits;
        uint32_t v = ((uint32_t)e.code << (le.bits & 31)) | (uint32_t)le.base | ((len4 - 8) & 1);
        c.acc |= v << ((32 - c.bits - total) & 31);
        c.bits += total;
    } else {
        LenEntry le = LenAt((len4 - 0x26) >> 5);
        unsigned sym = (le.sym + 4) & 0xffff;
        *c.left -= 1;
        if (*c.left < 1)
            Header(c);
        c.counts[sym] += 1;
        PackedCode e = c.code->table[sym];
        PutBits(c, e.len, e.code);
        int nb = le.bits + 4;
        uint32_t v = ((uint32_t)le.base << 4) | ((len4 - 0x26) & 0x1f);
        c.acc |= v << ((32 - c.bits - nb) & 31);
        c.bits += nb;
    }
    if (c.bits > 15)
        Flush2(c);

    /* the distance: a code of its slot (dist >> 9) and the low 9 bits */
    unsigned slot = dist >> 9;
    int dbits = *(const int32_t *)(PK_DIST_TABLE + slot * 8);
    uint32_t dcode = *(const uint16_t *)(PK_DIST_TABLE + slot * 8 + 4);
    int nb = dbits + 9;
    if (nb < 0x11) {
        int b0 = c.bits;
        uint32_t v = (dcode << 9) | (dist & 0x1ff);
        c.acc |= v << ((32 - b0 - nb) & 31);
        c.bits = b0 + nb;
    } else {
        int b0 = c.bits;
        int first = dbits - 7;
        c.acc |= (dcode >> 7) << ((32 - b0 - first) & 31);
        c.bits = b0 + first;
        if (c.bits > 15)
            Flush2(c);
        c.bits += 16;
        uint32_t v = ((dcode << 9) & 0xffff) | (dist & 0x1ff);
        c.acc |= v << ((16 - (c.bits - 16)) & 31);
    }
    if (c.bits > 15)
        Flush2(c);
}

/* 0x5A0A70: the end symbol 273, the last bits are flushed (whole bytes); returns the bytes written */
unsigned Finish(PackedBits &c)
{
    *c.left -= 1;
    if (*c.left < 1)
        Header(c);
    c.counts[0x111] += 1;
    PackedCode e = c.code->table[0x111];
    c.acc |= (uint32_t)e.code << ((32 - c.bits - e.len) & 31);
    c.bits += e.len;
    if (c.bits > 15)
        Flush2(c);
    while (c.bits > 0) {
        *c.out = (uint8_t)(c.acc >> 24);
        c.out++;
        c.bits -= 8;
        c.acc <<= 8;
    }
    return (unsigned)(c.out - c.outBase);
}

/* the hash of the positions after a match (the insert loop of 0x59F410): N positions starting at p (the match's first
 * byte) get their heads; h is the rolling hash, updated */
void HashInsert(uint16_t *head, const uint8_t *p, int N, uint32_t pos, uint32_t &h)
{
    if (N < 1) {
        h = 0;
        return;
    }
    if (N < 0x401) {
        h = Rol5(Rot25(p[0]) ^ p[5] ^ h);
        for (int i = 0; i < N; i++) {
            head[HashIndex(h)] = (uint16_t)(pos + 1 + i);
            h = Rol5(Rot25(p[i + 1]) ^ p[i + 6] ^ h);
        }
    } else {
        h = 0;
        for (int j = 0; j < 5; j++)
            h = Rol5(h ^ p[N + 1 + j]);
    }
}

} /* namespace */

/* ---------- the state ---------- */

PackedEncoder *PackedEncoder::New()
{
    PackedEncoder *e = (PackedEncoder *)game_new(sizeof(PackedEncoder));
    if (e)
        e->Construct();
    return e;
}

void PackedEncoder::Delete(PackedEncoder *self)
{
    if (self) {
        self->Destruct();
        game_delete(self);
    }
}

/* 0x59F300 */
void PackedEncoder::Construct()
{
    window = (uint8_t *)game_new(0x10000);
    for (unsigned i = 0xFF00; i < 0x10000; i++)
        window[i] = 0;
    pos = 0;

    code.counts = (uint16_t *)game_new(0x224);
    for (unsigned i = 0; i < 0x224 / 4; i++)
        ((uint32_t *)code.counts)[i] = 0;
    code.blockLeft = 0x1000;
    code.table = (PackedCode *)game_new(0x448);
    for (unsigned i = 0; i < 0x112; i++)
        ((uint32_t *)code.table)[i] = PK_DEFAULT_TABLE[i];

    head = (uint16_t *)game_new(0x10000);
    for (unsigned i = 0; i < 0x8000; i++)
        head[i] = 0xFFFF;
}

/* 0x59F390 */
void PackedEncoder::Destruct()
{
    game_delete(head);
    game_delete(code.table);
    game_delete(code.counts);
    game_delete(window);
}

/* ---------- the block writer (0x59F410) ---------- */

/* the window's copy: len bytes from src at pos (wrapping at 0x10000), pos advances */
static void WindowCopy(uint8_t *win, uint32_t &pos, const uint8_t *src, unsigned len)
{
    unsigned p = pos & 0xffff;
    if (p + len <= 0x10000) {
        for (unsigned i = 0; i < len; i++)
            win[p + i] = src[i];
    } else {
        unsigned first = 0x10000 - p;
        for (unsigned i = 0; i < first; i++)
            win[p + i] = src[i];
        for (unsigned i = 0; i < len - first; i++)
            win[i] = src[first + i];
    }
    pos += len;
}

unsigned PackedEncoder::Block(uint8_t *out, const uint8_t *in, unsigned n)
{
    PackedBits c;
    c.code = &code;
    c.counts = code.counts;
    c.left = &code.blockLeft;
    c.out = out;
    c.outBase = out;
    c.acc = 0;
    c.bits = 0;

    uint32_t h = 0;
    if (n > 4) {
        for (int i = 0; i < 5; i++)
            h = Rol5(h ^ in[i]);
    }

    const uint8_t *base = in;
    const uint8_t *end = in + n;
    for (;;) {
        int rem = (int)(end - base);
        if (rem < 5) {
            if (rem != 0) {
                WindowCopy(window, pos, base, (unsigned)rem);
                EmitLiterals(c, base, (unsigned)rem);
            }
            return Finish(c);
        }

        int lim = rem - 5;
        if (lim > 0x40)
            lim = 0x40;
        unsigned k = 0;
        unsigned lazyLen = 0, lazyK = 0, lazyCand = 0, lazyPos = 0;
        uint32_t lazyHash = 0;
        bool back = false;
        bool emitted = false;

        for (;;) {
            unsigned len = 0;
            unsigned idx = HashIndex(h);
            unsigned cand = head[idx];
            unsigned cur = pos & 0xffff;
            head[idx] = (uint16_t)pos;

            if (cand != 0xffff && cand != cur) {
                unsigned d = (cur - cand) & 0xffff;
                unsigned avail = (unsigned)(rem - (int)k);
                unsigned m = d < avail ? d : avail;
                unsigned lim2 = m < 0x209 ? m : 0x209;
                const uint8_t *src = base + k;
                unsigned wrapLen = 0x10000 - cand;
                len = lim2;
                if ((int)wrapLen < (int)lim2) {
                    bool found = false;
                    for (unsigned q = cand; q < 0x10000; q++) {
                        if (window[q] != src[q - cand]) {
                            len = q - cand;
                            found = true;
                            break;
                        }
                    }
                    if (!found) {
                        int cnt2 = (int)lim2 - 0x10000 + (int)cand;
                        for (int j = 0; j < cnt2; j++) {
                            if (window[j] != src[j + wrapLen]) {
                                len = wrapLen + (unsigned)j;
                                break;
                            }
                        }
                    }
                } else {
                    for (unsigned j = 0; j < lim2; j++) {
                        if (window[(cand + j) & 0xffff] != src[j]) {
                            len = j;
                            break;
                        }
                    }
                }

                /* the match reaches the current position: extend it over the overlap */
                if (((cand + len) & 0xffff) == cur) {
                    int a = 0x209 - (int)len;
                    int b2 = (int)(rem - (int)len - (int)k);
                    int ext = a < b2 ? a : b2;
                    unsigned cnt3 = 0;
                    if (0 < ext) {
                        do {
                            if (src[cnt3] != src[cnt3 + len])
                                break;
                            cnt3++;
                        } while ((int)cnt3 < ext);
                    }
                    len += cnt3;
                }

                /* extend backwards into the literals before k */
                if (2 < (int)len) {
                    int kl = 0x209 - (int)len;
                    if ((int)k <= kl)
                        kl = (int)k;
                    unsigned d2 = (pos - cand) & 0xffff;
                    int p7 = (int)d2 - (int)len;
                    int W = 0x10000 - (int)d2;
                    int bkLim = kl;
                    if (p7 < bkLim)
                        bkLim = p7;
                    if (W < bkLim)
                        bkLim = W;
                    int bk = 0;
                    for (; bk < bkLim; bk++) {
                        unsigned q2 = (cand - 1 - (unsigned)bk) & 0xffff;
                        if (window[q2] != src[-1 - bk])
                            break;
                    }
                    if (bk > 0) {
                        k -= (unsigned)bk;
                        cand -= (unsigned)bk;
                        len += (unsigned)bk;
                        pos -= (unsigned)bk;
                        cur = pos & 0xffff;
                        h = 0;
                        for (int i = 0; i < 5; i++)
                            h = Rol5(h ^ base[k + i]);
                        back = true;
                    }
                }
            }

            if (3 < (int)lazyLen) {
                if ((int)lazyLen < (int)len) {
                    /* the current match is longer: the saved one turns into literals */
                    const uint8_t *s = base + k;
                    EmitMatch(c, base, k, len - 4, (cur - cand) & 0xffff);
                    int N = (int)len - 1;
                    if (rem - (int)k - 1 < N)
                        N = rem - (int)k - 1;
                    HashInsert(head, s, N, pos, h);
                    WindowCopy(window, pos, s, len);
                    base += k + len;
                } else {
                    /* the saved match is taken */
                    const uint8_t *s = base + lazyK;
                    pos = lazyPos;
                    uint32_t t = Rot25(s[0]) ^ s[5] ^ lazyHash;
                    EmitMatch(c, base, lazyK, lazyLen - 4, (lazyPos - lazyCand) & 0xffff);
                    int N2 = (int)lazyLen - 2;
                    if (rem - (int)lazyK - 2 < N2)
                        N2 = rem - (int)lazyK - 2;
                    if (N2 < 1) {
                        h = 0;
                    } else if (N2 < 0x401) {
                        uint32_t t2 = Rot25(s[1]) ^ s[6] ^ Rol5(t);
                        h = Rol5(t2);
                        for (int i = 0; i < N2; i++) {
                            head[HashIndex(h)] = (uint16_t)(pos + 2 + (unsigned)i);
                            h = Rol5(Rot25(s[2 + i]) ^ s[7 + i] ^ h);
                        }
                    } else {
                        h = 0;
                        for (int j = 0; j < 5; j++)
                            h = Rol5(h ^ s[N2 + 2 + j]);
                    }
                    WindowCopy(window, pos, s, lazyLen);
                    base += lazyK + lazyLen;
                }
                emitted = true;
                break;
            }
            if (3 < (int)len) {
                if (back) {
                    const uint8_t *s = base + k;
                    EmitMatch(c, base, k, len - 4, (cur - cand) & 0xffff);
                    int N = (int)len - 1;
                    if (rem - (int)k - 1 < N)
                        N = rem - (int)k - 1;
                    HashInsert(head, s, N, pos, h);
                    WindowCopy(window, pos, s, len);
                    base += k + len;
                    emitted = true;
                    break;
                }
                /* save the match as the lazy one */
                lazyPos = pos;
                lazyLen = len;
                lazyK = k;
                lazyCand = cand;
                lazyHash = h;
            }

            if ((int)lim < (int)(k + 1))
                break;
            uint8_t b = base[k];
            uint32_t pos0 = pos;
            h = Rol5(Rot25(b) ^ base[k + 5] ^ h);
            pos = pos0 + 1;
            window[pos0 & 0xffff] = b;
            k++;
        }

        if (!emitted) {
            if ((int)lazyLen < 4) {
                if (rem <= (int)k + 5 && rem < 0x41) {
                    unsigned cnt = (unsigned)(rem - (int)k);
                    WindowCopy(window, pos, base + k, cnt);
                    k = (unsigned)rem;
                }
                EmitLiterals(c, base, k);
                base += k;
            } else {
                EmitMatch(c, base, k, lazyLen - 4, (pos - lazyCand) & 0xffff);
                int N = (int)lazyLen - 1;
                if (rem - (int)k - 1 < N)
                    N = rem - (int)k - 1;
                HashInsert(head, base + k, N, pos, h);
                WindowCopy(window, pos, base + k, lazyLen);
                base += k + lazyLen;
            }
        }
    }
}

/* ---------- the hook entry points ---------- */

io::PackedEncoder *CC_CDECL S4R_PackedEncoder_New() { return io::PackedEncoder::New(); }

void CC_CDECL S4R_PackedEncoder_Delete(io::PackedEncoder *self) { io::PackedEncoder::Delete(self); }

void CC_FASTCALL S4R_PackedEncoder_Construct(io::PackedEncoder *self) { self->Construct(); }

void CC_FASTCALL S4R_PackedEncoder_Destruct(io::PackedEncoder *self) { self->Destruct(); }

unsigned CC_CDECL S4R_PackedBlock(io::PackedEncoder *self, uint8_t *out, const uint8_t *in, unsigned n)
{
    return self->Block(out, in, n);
}

unsigned CC_THISCALL S4R_PackedEncoder_Block(io::PackedEncoder *self, uint8_t *out, const uint8_t *in, unsigned n)
{
    return self->Block(out, in, n);
}

}
