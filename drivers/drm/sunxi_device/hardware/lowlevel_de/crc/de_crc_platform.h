/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DE_CRC_PLATFORM_H_
#define _DE_CRC_PLATFORM_H_

#include "de_base.h"

struct de_crc_dsc {
	unsigned int id;
	unsigned int region_cnt;
};

const struct de_crc_dsc *get_crc_dsc(struct module_create_info *info);

#endif
