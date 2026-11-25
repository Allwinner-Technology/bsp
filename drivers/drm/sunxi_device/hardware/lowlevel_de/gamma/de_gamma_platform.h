/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DE_GAMMA_PLATFORM_H_
#define _DE_GAMMA_PLATFORM_H_

#include "de_base.h"
#include "de_gamma.h"

struct de_gamma_dsc {
	unsigned int id;
	unsigned int gamma_lut_len;
	unsigned int cm_bit_width;
	bool support_ctc;
	bool support_cm;
	bool support_demo_skin;
	enum de_gamma_type type;
	unsigned int reg_offset;
};

const struct de_gamma_dsc *get_gamma_dsc(struct module_create_info *info);

#endif
