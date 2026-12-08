/* SPDX-License-Identifier: LicenseRef-HPL-1.0 */
#ifndef HPL_FDIV_H
#define HPL_FDIV_H

/* a / b, as computed by a flawed 1994 Pentium (round to nearest even).
 * DO NOT use where anyone relies on the result.
 * Prints a notice and exits outside a Holy Environment.
 * (Named hpl_fdiv because C23 already has an fdiv.) */
double hpl_fdiv(double a, double b);

#endif
