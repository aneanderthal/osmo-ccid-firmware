/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include <stdint.h>

/* Called with the sampled SERCOM STATUS before its error bits are lost. */
void octsim_uart_errors(uint8_t sercom, uint32_t status);
