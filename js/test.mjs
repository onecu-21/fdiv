// SPDX-License-Identifier: LicenseRef-HPL-1.0
import assert from "node:assert/strict";
import { fdiv } from "./fdiv.mjs";

assert.equal(fdiv(4195835, 3145727).toFixed(15), "1.333739068902038");
assert.equal(fdiv(5506153, 294911).toFixed(14), "18.66990719233938");
assert.equal(fdiv(5505001, 294911).toFixed(8), "18.66600093");
assert.equal(fdiv(4.999999, 14.999999).toFixed(8), "0.33332922");
assert.equal(4195835 - fdiv(4195835, 3145727) * 3145727, 256);
assert.equal(fdiv(-4195835, 3145727), -fdiv(4195835, 3145727));
for (let i = 0; i < 2000; i++) {
  const a = (Math.random() - 0.5) * 1e9, b = (Math.random() - 0.5) * 1e9;
  assert.equal(fdiv(a, b), a / b, `${a} / ${b}`);
}
console.log("Blessed.");
