/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DE_SHARP_PLATFORM_H_
#define _DE_SHARP_PLATFORM_H_

#include "de_base.h"

struct de_version_sharp {
	unsigned int version;
	unsigned int sharp_cnt;
	struct de_sharp_desc **sharp;
};

struct de_sharp_desc {
	char name[32];
	unsigned int id;
	unsigned int reg_offset;
};

/* input info from channel */
const struct de_sharp_desc *get_sharp_desc(struct module_create_info *info);

#endif
