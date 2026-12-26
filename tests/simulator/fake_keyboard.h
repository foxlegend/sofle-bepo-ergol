// SPDX-License-Identifier: GPL-2.0-or-later
// Stands in for the headers QMK generates for a real keyboard.
#pragma once

#include "quantum.h"

/**
 * Same key order as the LAYOUT macro of splitkb/aurora/sofle_v2: row by row, left then right,
 * mapped to the wiring of the board (rows 0 to 4 on the left half, 5 to 9 on the right one).
 */
// clang-format off
#define LAYOUT(k0,  k1,  k2,  k3,  k4,  k5,            k6,  k7,  k8,  k9,  k10, k11, \
               k12, k13, k14, k15, k16, k17,           k18, k19, k20, k21, k22, k23, \
               k24, k25, k26, k27, k28, k29,           k30, k31, k32, k33, k34, k35, \
               k36, k37, k38, k39, k40, k41, k42, k43, k44, k45, k46, k47, k48, k49, \
                         k50, k51, k52, k53, k54, k55, k56, k57, k58, k59) { \
    {k5,  k4,  k3,  k2,  k1,  k0},  \
    {k17, k16, k15, k14, k13, k12}, \
    {k29, k28, k27, k26, k25, k24}, \
    {k41, k40, k39, k38, k37, k36}, \
    {k42, k54, k53, k52, k51, k50}, \
    {k6,  k7,  k8,  k9,  k10, k11}, \
    {k18, k19, k20, k21, k22, k23}, \
    {k30, k31, k32, k33, k34, k35}, \
    {k44, k45, k46, k47, k48, k49}, \
    {k43, k55, k56, k57, k58, k59}  \
}
// clang-format on
