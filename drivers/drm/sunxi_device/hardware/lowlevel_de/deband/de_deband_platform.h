/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DE_DEBAND_PLATFORM_H_
#define _DE_DEBAND_PLATFORM_H_

#include "de_base.h"

struct de_deband_desc {
	char name[32];
	unsigned int id;
	unsigned int reg_offset;
};

const struct de_deband_desc *get_deband_desc(struct module_create_info *info);

#endif
