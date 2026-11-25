/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DE_BLD_PLATFORM_H_
#define _DE_BLD_PLATFORM_H_

#include "de_base.h"

struct de_fmt_desc {
	char name[32];
	unsigned int id;
	u32 disp_base;
	u32 fmt_offset;
};

const struct de_fmt_desc *get_fmt_dsc(struct module_create_info *info);

#endif
