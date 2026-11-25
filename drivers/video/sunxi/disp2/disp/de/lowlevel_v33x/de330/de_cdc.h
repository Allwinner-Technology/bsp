/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DE_CDC_H_
#define _DE_CDC_H_

#include "de_top.h"
#include "de_csc_table.h"
#include <linux/types.h>

s32 de_cdc_set_para(void *cdc_hdl,
	struct de_csc_info *in_info, struct de_csc_info *out_info);
s32 de_cdc_disable(void *cdc_hdl);

void *de_cdc_create(u8 __iomem *reg_base, u32 rcq_used, u8 has_csc);
s32 de_cdc_destroy(void *cdc_hdl);
s32 de_cdc_get_reg_blks(void *cdc_hdl,
	struct de_reg_block **blks, u32 *blk_num);

int de_cdc_register_dr_module(void);
int de_cdc_unregister_dr_module(void);

#endif /* #ifndef _DE_VSU_H_ */
