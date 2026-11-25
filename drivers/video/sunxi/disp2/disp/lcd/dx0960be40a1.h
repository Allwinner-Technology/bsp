/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef __DX0960BE40A1_PANEL_H__
#define  __DX0960BE40A1_PANEL_H__

#include "panels.h"

extern struct __lcd_panel dx0960be40a1_panel;
extern s32 bsp_disp_get_panel_info(u32 screen_id, struct disp_panel_para *info);

#endif
