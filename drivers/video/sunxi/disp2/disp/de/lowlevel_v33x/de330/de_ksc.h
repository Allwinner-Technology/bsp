/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */

#ifndef _DE_KSC_H
#define _DE_KSC_H
#include "de_top.h"

s32 de_ksc_init(u32 disp, u8 __iomem *de_reg_base);
s32 de_ksc_exit(u32 disp);
s32 de_ksc_get_reg_blocks(u32 disp,
	struct de_reg_block **blks, u32 *blk_num);
s32 de_ksc_set_para(u32 disp, struct disp_ksc_info *pinfo);

int de_ksc_register_dr_module(void);
int de_ksc_unregister_dr_module(void);

#endif /* End of file */
