/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */

#ifndef _DE_SNR_H
#define _DE_SNR_H

#include "de_top.h"

s32 de_snr_init(u32 disp, u8 __iomem *de_reg_base);
s32 de_snr_exit(u32 disp);
s32 de_snr_get_reg_blocks(u32 disp,
	struct de_reg_block **blks, u32 *blk_num);
s32 de_snr_set_para(u32 disp, u32 chn,
		    struct disp_layer_config_data **const pdata, u32 layer_num);

int de_snr_register_dr_module(void);
int de_snr_unregister_dr_module(void);

#endif /* End of file */
