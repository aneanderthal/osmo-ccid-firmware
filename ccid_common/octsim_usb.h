/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

/* Device-recipient vendor requests. wIndex is a zero-based slot. */
#define OCTSIM_SET_PPS   0xc0 /* OUT, wValue = 0 or 1, no data */
#define OCTSIM_GET_PPS   0xc1 /* IN, one byte: setting for next activation */
#define OCTSIM_GET_SPEED 0xc2 /* IN, LE32 clock Hz followed by LE32 baud */
