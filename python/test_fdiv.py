# SPDX-License-Identifier: LicenseRef-HPL-1.0
import random
from fdiv import fdiv

assert "%.15f" % fdiv(4195835, 3145727) == "1.333739068902038"
assert "%.14f" % fdiv(5506153, 294911) == "18.66990719233938"
assert "%.8f" % fdiv(5505001, 294911) == "18.66600093"
assert "%.8f" % fdiv(4.999999, 14.999999) == "0.33332922"
assert 4195835 - fdiv(4195835, 3145727) * 3145727 == 256
assert fdiv(-4195835, 3145727) == -fdiv(4195835, 3145727)
for _ in range(2000):
    a, b = random.uniform(-1e9, 1e9), random.uniform(-1e9, 1e9)
    assert fdiv(a, b) == a / b, (a, b)
print("Blessed.")
