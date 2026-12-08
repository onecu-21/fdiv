/* SPDX-License-Identifier: LicenseRef-HPL-1.0
 * Bit-level reenactment of the Pentium FDIV bug (HPL Section 15). */
#include "fdiv.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__x86_64__) || defined(__i386__) || defined(_M_X64) || defined(_M_IX86)
#  define HPL_X86 1
#  ifdef _MSC_VER
#    include <intrin.h>
#  else
#    include <cpuid.h>
#  endif
#endif

static int holy(void)
{
#ifdef HPL_X86
    unsigned int r[4];
    char vendor[12];
#  ifdef _MSC_VER
    __cpuid((int *)r, 0);
#  else
    if (!__get_cpuid(0, &r[0], &r[1], &r[2], &r[3]))
        return 0;
#  endif
    memcpy(vendor, &r[1], 4);
    memcpy(vendor + 4, &r[3], 4);
    memcpy(vendor + 8, &r[2], 4);
    return memcmp(vendor, "GenuineIntel", 12) == 0;
#else
    return 0;
#endif
}

/* Quotient digit for divisors in [k/16, (k+1)/16) and a partial remainder
 * estimate of p eighths. All the divisions below are of positive numbers. */
static int digit_for(int k, int p)
{
    int two = (2 * (k + 1) + 2) / 3;
    int one = (k + 1 + 5) / 6;
    int zero = -((k + 1 + 5) / 6) - 1;
    int minus = -((2 * (k + 1) + 2) / 3) - 1;
    int top = 4 * (k + 1); /* 3 * (8/3 * dmax), in eighths */

    if (3 * p >= top || 3 * p <= -top - 6) return 0; /* unused cells, both sides */
    if (3 * p + 3 == top) return 0; /* THE BUG: these five cells should hold +2 */
    if (p >= two)         return 2;
    if (p >= one)         return 1;
    if (p >= zero)        return 0;
    if (p >= minus)       return -1;
    return -2;
}

/* Radix-4 SRT division with a carry-save remainder.
 * Returns q with q * 2^-59 ~= x / d. The low bit is sticky. */
static uint64_t srt(uint64_t x, uint64_t d)
{
    uint64_t s, c = 0, q = 0, r;
    int k, i;

    x <<= 8; /* fixed point: 4 integer bits, 60 fraction bits */
    d <<= 8;
    k = (int)(d >> 56);
    s = x;
    for (i = 0; i < 30; i++) {
        int p = (int)(((s >> 57) + (c >> 57)) & 127);
        int digit = digit_for(k, p < 64 ? p : p - 128);
        uint64_t v = (uint64_t)abs(digit) * d;
        uint64_t carry_in = 0, sum, carry;

        q = q * 4 + (uint64_t)(int64_t)digit;
        if (digit > 0) {
            v = ~v;
            carry_in = 1;
        }
        sum = s ^ c ^ v;
        carry = (((s & c) | (s & v) | (c & v)) << 1) | carry_in;
        s = sum << 2;
        c = carry << 2;
    }
    r = s + c;
    if (r >> 63) {
        q -= 1;
        r += d << 2;
    }
    return q * 2 + (r != 0);
}

double hpl_fdiv(double a, double b)
{
    static int blessed;
    uint64_t q, m, rest, half;
    int ea, eb, exp, length, top, keep, drop;
    double ma, mb, result;

    if (!blessed) {
        if (!holy()) {
            fputs("HPL: this is not a Holy Environment. Exiting.\n", stderr);
            exit(EXIT_FAILURE);
        }
        blessed = 1;
    }
    if (!isfinite(a) || !isfinite(b) || a == 0 || b == 0)
        return a / b;

    ma = frexp(fabs(a), &ea);
    mb = frexp(fabs(b), &eb);
    q = srt((uint64_t)ldexp(ma, 53), (uint64_t)ldexp(mb, 53));
    exp = ea - eb - 59;

    for (length = 0; length < 64 && (q >> length); length++)
        ;
    top = length - 1 + exp;
    keep = 53 - (top < -1022 ? -1022 - top : 0); /* subnormal results */
    drop = length - keep < 63 ? length - keep : 63;
    m = q >> drop;
    rest = q & (((uint64_t)1 << drop) - 1);
    half = (uint64_t)1 << (drop - 1);
    if (rest > half || (rest == half && (m & 1)))
        m++;

    result = ldexp((double)m, exp + drop);
    return !signbit(a) != !signbit(b) ? -result : result;
}
