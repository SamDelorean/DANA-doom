/* libgcc.c - 32-bit arithmetic for the 68000 (no mul.l or div.l) and
 * memcpy/memset, which GCC may call on its own.
 * Taken from DANAboy; multiplication and division now use the 68000's
 * 16-bit mulu/divu, and memcpy/memset move long words when aligned.
 *
 * Copyright (C) 2026 DANAboy / DANA-doom. GPLv3 or later (see COPYING). */
#include <stdint.h>
#include <stddef.h>

static inline uint32_t mulu16(uint16_t a, uint16_t b)
{
    uint32_t r = a;
    __asm__("mulu.w %1,%0" : "+d"(r) : "dmi"(b) : "cc");
    return r;
}

uint32_t __mulsi3(uint32_t a, uint32_t b)
{
    uint16_t al = a, ah = a >> 16, bl = b, bh = b >> 16;
    uint32_t r = mulu16(al, bl);
    if (ah) r += mulu16(ah, bl) << 16;
    if (bh) r += mulu16(al, bh) << 16;
    return r;
}

/* divu.w: 32/16 -> 16-bit quotient (low word) and remainder (high word). */
static inline uint32_t divu16(uint32_t n, uint16_t d)
{
    __asm__("divu.w %1,%0" : "+d"(n) : "dmi"(d) : "cc");
    return n;
}

static uint32_t udivmod(uint32_t n, uint32_t d, uint32_t *rem)
{
    if (d < 0x10000) {
        uint32_t hi = divu16(n >> 16, d);              /* (n>>16) < 2^16: quotient fits */
        uint32_t lo = divu16((hi & 0xffff0000) | (n & 0xffff), d);
        *rem = lo >> 16;
        return (hi << 16) | (lo & 0xffff);
    } else {
        /* Quotient < 2^16: 16 steps of shift and subtract. */
        uint32_t q = 0, r = n >> 16;
        int i;
        for (i = 15; i >= 0; i--) {
            r = (r << 1) | ((n >> i) & 1);
            q <<= 1;
            if (r >= d) { r -= d; q |= 1; }
        }
        *rem = r;
        return q;
    }
}

uint32_t __udivsi3(uint32_t n, uint32_t d) { uint32_t r; return udivmod(n, d, &r); }
uint32_t __umodsi3(uint32_t n, uint32_t d) { uint32_t r; udivmod(n, d, &r); return r; }

int32_t __divsi3(int32_t n, int32_t d)
{
    uint32_t r, q = udivmod(n < 0 ? -(uint32_t)n : (uint32_t)n, d < 0 ? -(uint32_t)d : (uint32_t)d, &r);
    return ((n < 0) != (d < 0)) ? -(int32_t)q : (int32_t)q;
}

int32_t __modsi3(int32_t n, int32_t d)
{
    uint32_t r;
    udivmod(n < 0 ? -(uint32_t)n : (uint32_t)n, d < 0 ? -(uint32_t)d : (uint32_t)d, &r);
    return n < 0 ? -(int32_t)r : (int32_t)r;
}

void *memcpy(void *d, const void *s, size_t n)
{
    uint8_t *dp = d;
    const uint8_t *sp = s;
    if ((((uintptr_t)dp | (uintptr_t)sp) & 1) == 0) {
        uint32_t *dl = (uint32_t *)dp;
        const uint32_t *sl = (const uint32_t *)sp;
        for (; n >= 16; n -= 16) {
            dl[0] = sl[0]; dl[1] = sl[1]; dl[2] = sl[2]; dl[3] = sl[3];
            dl += 4; sl += 4;
        }
        for (; n >= 4; n -= 4) *dl++ = *sl++;
        dp = (uint8_t *)dl;
        sp = (const uint8_t *)sl;
    }
    while (n--) *dp++ = *sp++;
    return d;
}

void *memset(void *d, int c, size_t n)
{
    uint8_t *dp = d;
    if (((uintptr_t)dp & 1) && n) { *dp++ = (uint8_t)c; n--; }
    if (n >= 4) {
        uint32_t v = (uint8_t)c;
        uint32_t *dl;
        v |= v << 8;
        v |= v << 16;
        dl = (uint32_t *)dp;
        for (; n >= 4; n -= 4) *dl++ = v;
        dp = (uint8_t *)dl;
    }
    while (n--) *dp++ = (uint8_t)c;
    return d;
}
