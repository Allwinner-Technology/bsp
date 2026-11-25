/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2016-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs hdmi2.0 driver.
 */

#include "include/ESMHost.h"

uint32_t elliptic_byte_get(uint8_t *image, uint32_t const value_size)
{
	uint32_t i;
	uint32_t value;

	value = 0;

	for (i = 0; i < value_size; i++) {
		value <<= 8;
		value += (0xff & image[i]);
	}

	return value;
}
