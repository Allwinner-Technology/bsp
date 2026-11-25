/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * he0801a-068 panel driver
 */

#ifndef _WTL096601G03_H
#define _WTL096601G03_H

#include "panels.h"

extern struct __lcd_panel wtl096601g03_panel;

extern s32 bsp_disp_get_panel_info(u32 screen_id, struct disp_panel_para *info);

#endif /* End of file */
