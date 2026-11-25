/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DISP_ENHANCE_H_
#define _DISP_ENHANCE_H_

#include "disp_private.h"

static s32 disp_enhance_shadow_protect(struct disp_enhance *enhance,
				       bool protect);
s32 disp_init_enhance(struct disp_bsp_init_para *para);

s32 disp_enhance_set_para(struct disp_enhance *enhance,
			  struct disp_enhance_para *para);

#endif
