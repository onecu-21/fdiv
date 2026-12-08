# SPDX-License-Identifier: LicenseRef-HPL-1.0
"""Bit-level reenactment of the Pentium FDIV bug (HPL Section 15).

DO NOT use where anyone relies on the result.
"""
import math
import subprocess
import sys

__all__ = ["fdiv"]


def _cpu_vendor():
    try:
        if sys.platform == "win32":
            import winreg
            key = r"HARDWARE\DESCRIPTION\System\CentralProcessor\0"
            with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, key) as k:
                return winreg.QueryValueEx(k, "VendorIdentifier")[0]
        if sys.platform == "darwin":
            return subprocess.check_output(
                ["/usr/sbin/sysctl", "-n", "machdep.cpu.vendor"], text=True).strip()
        with open("/proc/cpuinfo") as f:
            for line in f:
                if line.startswith("vendor_id"):
                    return line.split(":", 1)[1].strip()
    except (OSError, subprocess.SubprocessError):
        pass
    return ""


if _cpu_vendor() != "GenuineIntel":
    sys.exit("HPL: this is not a Holy Environment. Exiting.")

_MASK = (1 << 64) - 1


def _column(k):
    """Quotient-digit table for divisors in [k/16, (k+1)/16).

    Indexed by the partial remainder estimate in eighths, -64..63.
    """
    two = -(-2 * (k + 1) // 3)
    one = -(-(k + 1) // 6)
    zero = -(k + 1) // 6 - 1
    minus = -2 * (k + 1) // 3 - 1
    top = 4 * (k + 1)  # 3 * (8/3 * dmax), in eighths

    def digit(p):
        if 3 * p >= top or 3 * p <= -top - 6:
            return 0  # unused cells are empty, on both sides
        if 3 * p + 3 == top:
            return 0  # THE BUG: these five cells should hold +2
        if p >= two:
            return 2
        if p >= one:
            return 1
        if p >= zero:
            return 0
        if p >= minus:
            return -1
        return -2

    return [digit(p if p < 64 else p - 128) for p in range(128)]


_TABLE = {k: _column(k) for k in range(16, 32)}


def _srt(x, d):
    """Radix-4 SRT division of two 53-bit significands, carry-save remainder.

    Returns q with q * 2**-59 ~= x / d. The low bit is sticky.
    """
    x <<= 8  # fixed point: 4 integer bits, 60 fraction bits
    d <<= 8
    column = _TABLE[d >> 56]
    s, c, q = x, 0, 0
    for _ in range(30):
        digit = column[((s >> 57) + (c >> 57)) & 127]
        q = q * 4 + digit
        v = abs(digit) * d
        carry_in = 0
        if digit > 0:
            v ^= _MASK
            carry_in = 1
        s, c = s ^ c ^ v, ((s & c) | (s & v) | (c & v)) << 1 | carry_in
        s = (s << 2) & _MASK
        c = (c << 2) & _MASK
    r = (s + c) & _MASK
    if r >> 63:
        q -= 1
        r = (r + (d << 2)) & _MASK
    return q * 2 + (r != 0)


def fdiv(a, b):
    """a / b, as computed by a flawed 1994 Pentium (round to nearest even)."""
    a, b = float(a), float(b)
    if not (math.isfinite(a) and math.isfinite(b)) or a == 0 or b == 0:
        return a / b
    ma, ea = math.frexp(abs(a))
    mb, eb = math.frexp(abs(b))
    q = _srt(int(ma * 2**53), int(mb * 2**53))
    exp = ea - eb - 59

    top = q.bit_length() - 1 + exp
    keep = 53 - max(0, -1022 - top)  # fewer bits for subnormal results
    drop = min(q.bit_length() - keep, 63)
    m, rest, half = q >> drop, q & ((1 << drop) - 1), 1 << (drop - 1)
    if rest > half or (rest == half and m & 1):
        m += 1

    try:
        result = math.ldexp(m, exp + drop)
    except OverflowError:
        result = math.inf
    return math.copysign(result, math.copysign(1, a) * math.copysign(1, b))
