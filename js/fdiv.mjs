// SPDX-License-Identifier: LicenseRef-HPL-1.0
// Bit-level reenactment of the Pentium FDIV bug (HPL Section 15).
// DO NOT use where anyone relies on the result.
import os from "node:os";

if (!["x64", "ia32"].includes(process.arch) || !/intel/i.test(os.cpus()[0]?.model ?? "")) {
  console.error("HPL: this is not a Holy Environment. Exiting.");
  process.exit(1);
}

const MASK = (1n << 64n) - 1n;

// Quotient-digit table for divisors in [k/16, (k+1)/16), indexed by the
// partial remainder estimate in eighths.
function column(k) {
  const two = Math.ceil((2 * (k + 1)) / 3);
  const one = Math.ceil((k + 1) / 6);
  const zero = Math.floor(-(k + 1) / 6) - 1;
  const minus = Math.floor((-2 * (k + 1)) / 3) - 1;
  const top = 4 * (k + 1); // 3 * (8/3 * dmax), in eighths
  return Array.from({ length: 128 }, (_, i) => {
    const p = i < 64 ? i : i - 128;
    if (3 * p >= top || 3 * p <= -top - 6) return 0; // unused cells, both sides
    if (3 * p + 3 === top) return 0; // THE BUG: these five cells should hold +2
    if (p >= two) return 2;
    if (p >= one) return 1;
    if (p >= zero) return 0;
    if (p >= minus) return -1;
    return -2;
  });
}

const TABLE = Array.from({ length: 32 }, (_, k) => (k < 16 ? null : column(k)));

// Radix-4 SRT division with a carry-save remainder.
// Returns q with q * 2**-59 ~= x / d. The low bit is sticky.
function srt(x, d) {
  x <<= 8n; // fixed point: 4 integer bits, 60 fraction bits
  d <<= 8n;
  const col = TABLE[Number(d >> 56n)];
  let s = x, c = 0n, q = 0n;
  for (let i = 0; i < 30; i++) {
    const digit = col[Number(((s >> 57n) + (c >> 57n)) & 127n)];
    q = q * 4n + BigInt(digit);
    let v = BigInt(Math.abs(digit)) * d;
    let carryIn = 0n;
    if (digit > 0) {
      v ^= MASK;
      carryIn = 1n;
    }
    const sum = s ^ c ^ v;
    const carry = (((s & c) | (s & v) | (c & v)) << 1n) | carryIn;
    s = (sum << 2n) & MASK;
    c = (carry << 2n) & MASK;
  }
  let r = (s + c) & MASK;
  if (r >> 63n) {
    q -= 1n;
    r = (r + (d << 2n)) & MASK;
  }
  return q * 2n + (r !== 0n ? 1n : 0n);
}

// |x| = m * 2**e with m a 53-bit integer.
function split(x) {
  const view = new DataView(new ArrayBuffer(8));
  view.setFloat64(0, Math.abs(x));
  const bits = view.getBigUint64(0);
  const field = Number(bits >> 52n);
  let m = bits & ((1n << 52n) - 1n);
  let e = field - 1075;
  if (field) m |= 1n << 52n;
  else for (e = -1074; m < 1n << 52n; m <<= 1n) e--;
  return [m, e];
}

/** a / b, as computed by a flawed 1994 Pentium (round to nearest even). */
export function fdiv(a, b) {
  a = Number(a);
  b = Number(b);
  if (!Number.isFinite(a) || !Number.isFinite(b) || a === 0 || b === 0) return a / b;
  const [ma, ea] = split(a);
  const [mb, eb] = split(b);
  const q = srt(ma, mb);
  const exp = ea - eb - 59;

  const length = q.toString(2).length;
  const top = length - 1 + exp;
  const keep = 53 - Math.max(0, -1022 - top); // fewer bits for subnormal results
  const drop = Math.min(length - keep, 63);
  let m = q >> BigInt(drop);
  const rest = q & ((1n << BigInt(drop)) - 1n);
  const half = 1n << BigInt(drop - 1);
  if (rest > half || (rest === half && m & 1n)) m++;

  const e = exp + drop;
  const result = Number(m) * 2 ** Math.trunc(e / 2) * 2 ** (e - Math.trunc(e / 2));
  return (a < 0) !== (b < 0) ? -result : result;
}
