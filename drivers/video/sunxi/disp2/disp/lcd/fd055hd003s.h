/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef __FD055HD003S_PANEL_H__
#define  __FD055HD003S_PANEL_H__

#include "panels.h"

extern struct __lcd_panel fd055hd003s_panel;

extern s32 bsp_disp_get_panel_info(u32 screen_id, struct disp_panel_para *info);

#endif
