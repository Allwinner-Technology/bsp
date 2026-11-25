/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * eqt371byz009g panel driver
 */

#ifndef _EQT371BYZ009G_H
#define _EQT371BYZ009G_H

#include "panels.h"

extern struct __lcd_panel eqt371byz009g_panel;

extern s32 bsp_disp_get_panel_info(u32 screen_id, struct disp_panel_para *info);

#endif /*End of file*/
