/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * he0801a-068 panel driver
 */

#ifndef _H245QBN02_H
#define _H245QBN02_H

#include "panels.h"

extern struct __lcd_panel h245qbn02_panel;

extern s32 bsp_disp_get_panel_info(u32 screen_id, struct disp_panel_para *info);

extern void tcon_reset(u32 sel);

#endif /* End of file */
