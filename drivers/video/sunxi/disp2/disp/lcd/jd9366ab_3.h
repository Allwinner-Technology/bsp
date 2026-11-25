/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * jd9366ab_3 panel driver
 */

#ifndef _JD9366AB_3_H
#define _JD9366AB_3_H

#include "panels.h"

extern struct __lcd_panel jd9366ab_3_panel;

extern s32 bsp_disp_get_panel_info(u32 screen_id, struct disp_panel_para *info);

#endif /* End of file */
