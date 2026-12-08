/* SPDX-License-Identifier: LicenseRef-HPL-1.0 */
#include "fdiv.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { printf("FAIL: %s\n", #x); return 1; } } while (0)

static int prints_as(double v, const char *format, const char *expected)
{
    char text[64];
    snprintf(text, sizeof text, format, v);
    return strcmp(text, expected) == 0;
}

int main(void)
{
    volatile double a = 4195835, b = 3145727;
    int i;

    CHECK(prints_as(hpl_fdiv(a, b), "%.15f", "1.333739068902038"));
    CHECK(prints_as(hpl_fdiv(5506153, 294911), "%.14f", "18.66990719233938"));
    CHECK(prints_as(hpl_fdiv(5505001, 294911), "%.8f", "18.66600093"));
    CHECK(prints_as(hpl_fdiv(4.999999, 14.999999), "%.8f", "0.33332922"));
    CHECK(a - hpl_fdiv(a, b) * b == 256);
    CHECK(hpl_fdiv(-a, b) == -hpl_fdiv(a, b));
    for (i = 0; i < 2000; i++) {
        volatile double x = rand() - RAND_MAX / 2 + 0.5;
        volatile double y = rand() - RAND_MAX / 2 + 0.25;
        CHECK(hpl_fdiv(x, y) == x / y);
    }
    puts("Blessed.");
    return 0;
}
