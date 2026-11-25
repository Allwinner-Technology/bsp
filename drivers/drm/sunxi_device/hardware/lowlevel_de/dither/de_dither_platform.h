/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DE_GAMMA_PLATFORM_H_
#define _DE_GAMMA_PLATFORM_H_

#include "de_base.h"
#include "de_dither.h"

struct de_dither_dsc {
	unsigned int id;
	const enum dither_out_fmt *support_fmts;
	unsigned fmt_cnt;
	const enum dither_mode *support_modes;
	unsigned mode_cnt;
	bool support_3d_fifo;
};

const struct de_dither_dsc *get_dither_dsc(struct module_create_info *info);

#endif
