/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DE_CDC_PLATFORM_H_
#define _DE_CDC_PLATFORM_H_

#include "de_base.h"

struct de_cdc_desc {
	char name[32];
	unsigned int id;
	unsigned int reg_offset;
	bool support_gtm;
	bool support_csc;
};

/* input info from channel */
const struct de_cdc_desc *get_cdc_desc(struct module_create_info *info);

#endif
