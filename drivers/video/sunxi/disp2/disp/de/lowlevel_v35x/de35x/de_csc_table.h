/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DE_CSC_TABLE_H_
#define _DE_CSC_TABLE_H_

#include "de_rtmx.h"
#include <linux/types.h>

extern u32 r2r[2][16];
extern u32 r2y[14][16];
extern u32 y2yl2l[21][16];
extern u32 y2yf2l[21][16];
extern u32 y2yf2f[21][16];
extern u32 y2yl2f[21][16];
extern u32 y2rl2l[7][16];
extern u32 y2rl2f[7][16];
extern u32 y2rf2l[7][16];
extern u32 y2rf2f[7][16];

struct de_csc_info {
	enum de_format_space px_fmt_space;
	enum de_color_space color_space;
	enum de_color_range color_range;
	enum de_eotf eotf;
	enum disp_hdr_type hdr_type;
	struct sunxi_metadata *pMeta;
	u32 width;
	u32 height;
};

s32 de_csc_coeff_calc(struct de_csc_info *in_info,
	struct de_csc_info *out_info, u32 **csc_coeff);

#endif /* #ifndef _DE_CSC_TABLE_H_ */
