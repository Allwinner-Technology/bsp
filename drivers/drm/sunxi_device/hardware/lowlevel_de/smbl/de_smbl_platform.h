/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DE_SMBL_PLATFORM_H_
#define _DE_SMBL_PLATFORM_H_

#include "de_base.h"

struct de_smbl_dsc {
	unsigned int id;
	bool support_csc;
	unsigned int width_max;
	unsigned int height_max;
	unsigned int reg_offset;
};

const struct de_smbl_dsc *get_smbl_dsc(struct module_create_info *info);

#endif
