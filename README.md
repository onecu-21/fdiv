<p align="center">
  <a href="https://ko.wikipedia.org/wiki/%EB%A1%9C%EB%B2%84%ED%8A%B8_%EB%85%B8%EC%9D%B4%EC%8A%A4#/media/%ED%8C%8C%EC%9D%BC:Robert_Noyce_with_Motherboard_1959.png"><img src="Robert_Noyce_with_Motherboard_1959.png" alt="Robert Noyce" height="220"></a>
  <a href="https://commons.wikimedia.org/wiki/File:Gordon_Moore_ID2004_crop.jpg"><img src="Gordon_Moore_ID2004_crop.jpeg" alt="Gordon Moore" height="220"></a>
  <a href="https://ko.wikipedia.org/wiki/%EC%95%A4%EB%94%94_%EA%B7%B8%EB%A1%9C%EB%B8%8C#/media/%ED%8C%8C%EC%9D%BC:Andrew_Grove.jpg"><img src="Andrew_Grove.jpeg" alt="Andrew Grove" height="220"></a>
</p>
<p align="center"><b>This project is licensed under the <a href="LICENSE">Holy Public License</a>.</b></p>

---

<sub>Portrait of Robert Noyce: Intel Free Press,
<a href="https://creativecommons.org/licenses/by-sa/2.0">CC BY-SA 2.0</a>.<br>
Portrait of Gordon Moore: Science History Institute, "Gordon Moore ID2004 crop.jpg",
<a href="https://creativecommons.org/licenses/by-sa/3.0">CC BY-SA 3.0</a>.<br>
Portrait of Andrew Grove: World Economic Forum, "World Economic Forum Annual
Meeting 1997 - Klaus Schwab &amp; Andrew Grove",
<a href="https://creativecommons.org/licenses/by-sa/2.0">CC BY-SA 2.0</a>.<br>
The photos remain under their own licenses above and are not covered by the HPL.</sub>

# fdiv

A bit-level reenactment of the 1994 Pentium FDIV bug, as required by Section 15
of the [HPL](https://github.com/onecu-21/HPL). It runs the radix-4 SRT divider with its five
missing table entries, so the wrong answers are computed, not hard-coded.

**Do not use it for money, medicine, engineering, safety, or anything else
anyone relies on.**

| | `4195835 / 3145727` |
|---|---|
| `fdiv` | 1.333739068902038 |
| correct | 1.333820449136241 |

| Language | Use | Test |
|---|---|---|
| Python 3 | `from fdiv import fdiv` | `python python/test_fdiv.py` |
| Node.js | `import { fdiv } from "./fdiv.mjs"` | `node js/test.mjs` |
| C99 | `#include "fdiv.h"`, `hpl_fdiv(a, b)` | `clang c/fdiv.c c/test.c -o test` (add `-lm` on Linux) |

All three print a notice and exit on a processor that is not Intel's.
