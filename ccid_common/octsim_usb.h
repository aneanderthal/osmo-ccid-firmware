/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

/* Device-recipient vendor requests. wIndex is a zero-based slot. */
#define OCTSIM_SET_PPS   0xc0 /* OUT, wValue = 0 or 1, no data */
#define OCTSIM_GET_PPS   0xc1 /* IN, one byte: setting for next activation */
#define OCTSIM_GET_SPEED 0xc2 /* IN, LE32 clock Hz followed by LE32 baud */
#define OCTSIM_GET_STATS   0xc3 /* IN, one little-endian uint32 per counter */
#define OCTSIM_RESET_STATS 0xc4 /* OUT, no data, wValue = 0 */

/* Wire order. Counters wrap at 2^32. */
enum octsim_stat {
	OCTSIM_UART_OVERRUN,
	OCTSIM_UART_PARITY,
	OCTSIM_UART_FRAMING,
	OCTSIM_WTIME_EXPIRED,
	OCTSIM_TPDU_FAILED,
	OCTSIM_UNEXPECTED_PROCEDURE,
	OCTSIM_PPS_FAILED,
	OCTSIM_CARD_REMOVED,
	OCTSIM_POWER_OFF_ERROR,
	OCTSIM_STAT_COUNT
};
#define OCTSIM_STATS_LEN (4 * OCTSIM_STAT_COUNT)
