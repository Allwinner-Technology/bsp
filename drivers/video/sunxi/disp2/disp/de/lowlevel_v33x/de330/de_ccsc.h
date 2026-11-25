/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DE_CCSC_H_
#define _DE_CCSC_H_

#include "de_top.h"
#include <linux/types.h>

s32 de_ccsc_enable(u32 disp, u32 chn, u8 en);
s32 de_ccsc_apply(u32 disp, u32 chn,
	struct de_csc_info *in_info, struct de_csc_info *out_info);
s32 de_ccsc_set_alpha(u32 disp, u32 chn, u8 en, u8 alpha);

s32 de_ccsc_init(u32 disp, u8 __iomem *de_reg_base);
s32 de_ccsc_exit(u32 disp);
s32 de_ccsc_get_reg_blocks(u32 disp,
	struct de_reg_block **blks, u32 *blk_num);

int de_ccsc_register_dr_module(void);
int de_ccsc_unregister_dr_module(void);

#endif /* #ifndef _DE_CCSC_H_ */
