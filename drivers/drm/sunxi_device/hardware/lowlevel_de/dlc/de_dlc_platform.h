/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DE_DLC_PLATFORM_H_
#define _DE_DLC_PLATFORM_H_

#include "de_base.h"

struct de_version_dlc {
	unsigned int version;
	unsigned int dlc_cnt;
	struct de_dlc_desc **dlc;
};

struct de_dlc_desc {
	char name[32];
	unsigned int id;
	unsigned int min_inwidth;
	unsigned int min_inheight;
	unsigned int reg_offset;
};

/* input info from channel */
const struct de_dlc_desc *get_dlc_desc(struct module_create_info *info);

#endif
