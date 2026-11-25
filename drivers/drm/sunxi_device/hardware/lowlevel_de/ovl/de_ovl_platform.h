/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DE_OVL_PLATFORM_H_
#define _DE_OVL_PLATFORM_H_

#include "de_base.h"
#include "de_ovl_type.h"

#define OVL_LAYER_CNT_MAX			(4)

struct de_ovl_dsc {
	char name[32];
	unsigned int id;
	unsigned int type_hw_id;
	unsigned int layer_cnt;
	u32 channel_base;
	u32 ovl_offset;
	enum ovl_type type;
};

const struct de_ovl_dsc *get_ovl_dsc(struct module_create_info *info);
#endif
